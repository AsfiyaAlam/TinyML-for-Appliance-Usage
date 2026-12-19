"""Event-based, masked hostel training. Run from the repository root."""

from pathlib import Path
import json
import hashlib
import numpy as np
import pandas as pd
from sklearn.linear_model import LogisticRegression
from concurrent.futures import ProcessPoolExecutor
from multiprocessing import get_context
from itertools import product
from sklearn.metrics import average_precision_score

D = Path("data/hostel/events")
M = Path("ml/hostel/model")
R = Path("docs/reports")
devices = ["light", "charger", "kettle"]
schema = json.loads((D / "schema.json").read_text())
names = schema["inputs"]


def predict(x, w):
    acts = [x]
    for a, b in zip(w[0:-2:2], w[1:-2:2]):
        acts.append(np.maximum(0, acts[-1] @ a + b))
    logits = acts[-1] @ w[-2] + w[-1]
    return acts, 1 / (1 + np.exp(-np.clip(logits, -60, 60)))


def network(x, y, mask, tr, cal, width, weighted, seed):
    rng = np.random.default_rng(seed)
    dims = [x.shape[1], *width, 3]
    weights = []
    for a, b in zip(dims, dims[1:]):
        weights.extend([rng.normal(0, np.sqrt(2 / a), (a, b)), np.zeros(b)])
    pos = y[tr].sum(0)
    ratio = (mask[tr].sum(0) - pos) / pos
    scale = mask * (1 + y * ((np.sqrt(ratio) if weighted else np.ones(3)) - 1))
    m, v = [0] * len(weights), [0] * len(weights)
    best = np.inf
    step = 0
    history = []
    for epoch in range(1, 101):
        order = rng.permutation(tr)
        for i in range(0, len(order), 64):
            ix = order[i : i + 64]
            a, p = predict(x[ix], weights)
            grad = (p - y[ix]) * scale[ix] / scale[ix].sum()
            step += 1
            for j in reversed(range(len(dims) - 1)):
                dw = a[j].T @ grad + 1e-5 * weights[2 * j]
                db = grad.sum(0)
                if j:
                    grad = (grad @ weights[2 * j].T) * (a[j] > 0)
                for k, g in [(2 * j, dw), (2 * j + 1, db)]:
                    m[k] = 0.9 * m[k] + 0.1 * g
                    v[k] = 0.999 * v[k] + 0.001 * g * g
                    weights[k] -= (
                        0.002
                        * (m[k] / (1 - 0.9**step))
                        / (np.sqrt(v[k] / (1 - 0.999**step)) + 1e-8)
                    )
        losses = []
        for ix in (tr, cal):
            p = predict(x[ix], weights)[1]
            losses.append(
                float(
                    -np.average(
                        np.log(np.where(y[ix], p, 1 - p).clip(1e-10)), weights=scale[ix]
                    )
                )
            )
        history.append(losses)
        if losses[1] < best - 1e-6:
            best = losses[1]
            saved = [a.astype("f") for a in weights]
            stop = epoch
        if epoch - stop >= 10:
            break
    return saved, dict(epoch=stop, loss=history)


def load():
    global x, y, mask, weeks, t, starts, lead
    df = pd.read_csv(D / "opportunities.csv")
    df = df.dropna(subset=schema["targets"], how="all")
    x = df[names].to_numpy(dtype="f")
    targets = df[schema["targets"]]
    mask = targets.notna().to_numpy()
    y = targets.fillna(0).to_numpy(dtype=float)
    weeks = df.week.to_numpy()
    ev = pd.read_csv(D / "events.csv")
    origin = pd.Timestamp(ev.timestamp.iloc[0])

    def sec(s):
        return (pd.to_datetime(s) - origin).dt.total_seconds().to_numpy(dtype=int)

    t = sec(df.timestamp)
    starts = [
        sec(ev.loc[(ev.appliance == d) & (ev.event_type == "manual_on"), "timestamp"])
        for d in devices
    ]
    lead = np.stack(
        [np.r_[s, 10**9][s.searchsorted(t, "right")] - t for s in starts], axis=1
    )
    assert np.all((lead[mask] <= 3600) == y[mask])
    assert np.all(t + 3600 < weeks * 604800) and np.isfinite(x).all()


def block(a, b):
    return np.flatnonzero((weeks >= a) & (weeks <= b))


def event_counts(ix, p, j, q):
    hits = []
    fired = 0
    next_time = -1
    for k in ix[p >= q]:
        if t[k] < next_time:
            continue
        fired += 1
        next_time = t[k] + 3600
        if lead[k, j] <= 3600:
            hits.append(k)
    assert len(set(t[hits] + lead[hits, j])) == len(hits)
    return len(hits), fired - len(hits), lead[hits, j].tolist()


def evaluate(ix, p, thresholds=None):
    a, b = weeks[ix].min(), weeks[ix].max()
    days = 7 * (b - a + 1)
    rows = []
    leads = []
    qs = []
    for j, d in enumerate(devices):
        ok = mask[ix, j]
        u = ix[ok]
        scores = p[ok, j]
        events = int(((starts[j] >= (a - 1) * 604800) & (starts[j] < b * 604800)).sum())
        reachable = len(set((t[u] + lead[u, j])[lead[u, j] <= 3600]))
        if thresholds is None:
            # Favor event F1 while also rewarding correct eligible windows.
            best = (0, 0, 1.1)
            for percent in range(5, 100):
                q = percent / 100
                tp, fp, _ = event_counts(u, scores, j, q)
                if fp <= days * 0.5:
                    hit = scores >= q
                    row_f1 = 2 * y[u, j][hit].sum() / (hit.sum() + y[u, j].sum())
                    score = 0.75 * 2 * tp / (tp + fp + events) + 0.25 * row_f1
                    best = max(best, (score, -fp, round(float(q), 2)))
            q = best[2]
        else:
            q = thresholds[j]
        qs.append(q)
        tp, fp, lag = event_counts(u, scores, j, q)
        leads += lag
        rows.append(
            dict(
                device=d,
                events=events,
                unreachable=events - reachable,
                tp=tp,
                fp=fp,
                ap=average_precision_score(y[u, j], scores),
                lead_min=np.median(lag) / 60 if lag else None,
            )
        )
    total = {k: sum(r[k] for r in rows) for k in ("events", "unreachable", "tp", "fp")}
    rows.append(
        dict(
            device="all",
            **total,
            ap=average_precision_score(y[ix][mask[ix]], p[mask[ix]]),
            lead_min=np.median(leads) / 60 if leads else None,
        )
    )
    for r in rows:
        n, tp, fp = r["events"], r["tp"], r["fp"]
        r.update(
            fn=n - tp,
            precision=tp / (tp + fp) if tp + fp else None,
            recall=tp / n,
            f1=2 * tp / (n + tp + fp),
            false_per_day=fp / days,
        )
    rows[-1]["macro"] = np.mean([r["f1"] for r in rows[:3]])
    return pd.DataFrame(rows), qs


def basis(kind):
    """Fixed dense ReLU features inside the model, retaining the original input contract."""
    if not kind:
        return []
    columns = []

    def add(b, **features):
        col = np.zeros(len(names))
        for name, value in features.items():
            col[names.index(name)] = value
        columns.append((col, b))

    for name in names:
        add(float(name in names[:4]), **{name: 1})
    # Localized time-of-day features, continuous across midnight.
    radius = 1.5 if kind == 1 else 2.5
    scale = 1 / (1 - np.cos(radius * np.pi / 12))
    for hour in range(24):
        angle = hour * np.pi / 12
        add(1 - scale, time_sin=scale * np.sin(angle), time_cos=scale * np.cos(angle))
    for offset in [0, 0.25, 0.5, 0.75]:
        add(-4 * offset, departure_in_3h=4)
    for d in devices:
        for field in ("start", "off"):
            for hours in (0.5, 3):
                add(1, **{f"{d}_{field}_age": -24 / hours})
    a, b = zip(*columns)
    return [np.array(a, dtype="f").T, np.array(b, dtype="f")]


def fit(spec, last):
    kind, width, weighted, seed = spec
    tr, cal = block(1, last - 1), block(last, last)
    prefix = basis(kind)
    z = np.maximum(0, x @ prefix[0] + prefix[1]) if prefix else x
    if width:
        w, log = network(z, y, mask, tr, cal, width, weighted, seed)
    else:
        models = []
        for j in range(3):
            u = tr[mask[tr, j]]
            model = LogisticRegression(
                C=0.5, max_iter=500, class_weight="balanced" if weighted else None
            )
            models.append(model.fit(z[u], y[u, j]))
        w = [
            np.stack([m.coef_[0] for m in models], 1).astype("f"),
            np.array([m.intercept_[0] for m in models], dtype="f"),
        ]
        log = {"loss": [], "epoch": None}
    w = prefix + w
    _, q = evaluate(cal, predict(x[cal], w)[1])
    return w, q, log


def windows(ix, p, q):
    rows = []
    for j, name in enumerate(devices + ["all"]):
        m = mask[ix].copy()
        if j < 3:
            m[:, np.arange(3) != j] = False
        actual = y[ix][m].astype(bool)
        pred = (p >= q)[m]
        tn, fp, fn, tp = np.bincount(2 * actual + pred, minlength=4).tolist()
        rows.append(
            dict(
                device=name,
                tn=tn,
                fp=fp,
                fn=fn,
                tp=tp,
                accuracy=(tn + tp) / len(actual),
                precision=tp / max(tp + fp, 1),
                recall=tp / (tp + fn),
                f1=2 * tp / (2 * tp + fp + fn),
            )
        )
    return pd.DataFrame(rows)


def score(spec):
    values = []
    for last in [6, 8]:
        w, q, _ = fit(spec, last)
        ix = block(last + 1, last + 2)
        p = predict(x[ix], w)[1]
        events = evaluate(ix, p, q)[0]
        row = windows(ix, p, q)
        values.append(
            [
                events.iloc[-1].macro,
                row.f1[:3].mean(),
                row.iloc[-1].accuracy,
                events.iloc[-1].false_per_day,
            ]
        )
    e, r, a, f = np.mean(values, axis=0)
    return dict(
        model=str(spec),
        macro=e,
        window_f1=r,
        accuracy=a,
        false_per_day=f,
        score=0.65 * e + 0.30 * r + 0.05 * a,
    )


def search():
    candidates = [
        s
        for s in product(
            [0, 1, 2],
            [(), (16,), (32,), (16, 8), (32, 16), (64, 32)],
            [False, True],
            [42, 123],
        )
        if s[1] or s[-1] == 42
    ]
    with ProcessPoolExecutor(
        max_workers=4, initializer=load, mp_context=get_context("spawn")
    ) as pool:
        rows = list(pool.map(score, candidates))
    table = pd.DataFrame(rows)
    best = table.sort_values(["score", "false_per_day"], ascending=[False, True]).index[
        0
    ]
    return candidates[best], table


def finalize(spec, table):
    M.mkdir(parents=True, exist_ok=True)
    R.mkdir(parents=True, exist_ok=True)
    table.to_csv(R / "validation.csv", index=False)
    key = "hostel_activation"
    w, q, log = fit(spec, 10)
    config = dict(
        **schema,
        selected=key,
        thresholds=q,
        parameters=sum(a.size for a in w),
        trainable_parameters=sum(a.size for a in w[2 if spec[0] else 0 :]),
        layers=[len(names)] + [len(a) for a in w[1::2]],
        epoch=log["epoch"],
        basis=spec[0],
        weighted=spec[2],
        seed=spec[3],
        training_sha256=hashlib.sha256(
            (D / "opportunities.csv").read_bytes()
        ).hexdigest(),
    )
    np.savez(M / "weights.npz", *w)
    (M / "config.json").write_text(json.dumps(config, indent=2))
    (R / "history.json").write_text(json.dumps({key: log}, indent=2))
    ix = block(11, 12)
    p = predict(x[ix], w)[1]
    final = evaluate(ix, p, q)[0]
    rows = windows(ix, p, q)
    final.to_csv(R / "test.csv", index=False)
    rows.to_csv(R / "windows.csv", index=False)
    print(
        spec,
        q,
        log["epoch"],
        final.round(4).to_string(index=False),
        rows.round(4).to_string(index=False),
        sep="\n",
    )


if __name__ == "__main__":
    load()
    finalize(*search())
