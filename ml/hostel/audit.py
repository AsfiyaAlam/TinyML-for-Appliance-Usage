"""Read-only diagnostics for the frozen hostel model. Run from the repository root."""

import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
import pandas as pd
from sklearn.metrics import balanced_accuracy_score, matthews_corrcoef
from threadpoolctl import threadpool_limits

import train as t
from events import build


def checksums():
    for manifest in ("dataset.sha256", "model.sha256"):
        for line in (t.R / manifest).read_text().splitlines():
            digest, path = line.split("  ", 1)
            if hashlib.sha256(Path(path).read_bytes()).hexdigest() != digest:
                raise ValueError(f"Checksum mismatch: {path}")


def leakage_checks():
    # The existing verifier writes weekly counts. Run it on an isolated copy.
    with tempfile.TemporaryDirectory() as work:
        for folder in ("data/hostel", "ml/hostel/events"):
            shutil.copytree(folder, Path(work) / folder)
        subprocess.run(
            [sys.executable, "-B", "ml/hostel/events/verify.py"], cwd=work, check=True
        )
    events = build.read(t.D / "events.csv")
    plans = {}
    for day, row in enumerate(build.read(build.BASE / "scenario.csv")):
        if row["planned_leave"]:
            h, m = map(int, row["planned_leave"].split(":"))
            plans[day] = day * 86400 + h * 3600 + m * 60
    stored = pd.read_csv(t.D / "opportunities.csv")
    for week in range(1, 13):
        prefix = [e for e in events if int(e["week"]) <= week]
        rows = build.features(prefix, {d: p for d, p in plans.items() if d < 7 * week})[
            0
        ]
        expected = stored[stored.week <= week]
        assert [r["timestamp"] for r in rows] == expected.timestamp.tolist()
        np.testing.assert_allclose(
            pd.DataFrame(rows)[t.names], expected[t.names], atol=1e-8
        )
    print("PASS all 28 inputs reconstructed at 12 chronological cutoffs")


def metrics(ix, p, q):
    labels = t.y[ix][t.mask[ix]]
    pred = (p >= q)[t.mask[ix]]
    w = t.windows(ix, p, q).iloc[-1]
    e = t.evaluate(ix, p, q)[0].iloc[-1]
    return dict(
        acc=w.accuracy,
        balanced=balanced_accuracy_score(labels, pred),
        MCC=matthews_corrcoef(labels, pred),
        precision=w.precision,
        recall=w.recall,
        F1=w.f1,
        event_F1=e.f1,
        false_day=e.false_per_day,
    )


def show(title, rows):
    print("\n" + title)
    print(pd.DataFrame.from_dict(rows, orient="index").round(4).to_string())


def audit():
    checksums()
    leakage_checks()
    t.load()
    c = json.loads((t.M / "config.json").read_text())
    assert c["inputs"] == t.names and c["targets"] == t.schema["targets"]
    assert (
        c["training_sha256"]
        == hashlib.sha256((t.D / "opportunities.csv").read_bytes()).hexdigest()
    )
    spec = (c["basis"], tuple(c["layers"][-3:-1]), c["weighted"], c["seed"])
    with np.load(t.M / "weights.npz") as saved:
        w = list(saved.values())
    q = c["thresholds"]
    rows = {}
    for label, a, b in [
        ("train", 1, 9),
        ("calibration", 10, 10),
        ("benchmark", 11, 12),
        ("week11", 11, 11),
        ("week12", 12, 12),
    ]:
        ix = t.block(a, b)
        p = t.predict(t.x[ix], w)[1]
        rows[label] = metrics(ix, p, q)
        if label == "benchmark":
            print("Always-negative accuracy", round(1 - t.y[ix][t.mask[ix]].mean(), 4))
            for filename, table in [
                ("windows", t.windows(ix, p, q)),
                ("test", t.evaluate(ix, p, q)[0]),
            ]:
                pd.testing.assert_frame_equal(
                    table,
                    pd.read_csv(t.R / (filename + ".csv")),
                    check_dtype=False,
                    atol=1e-6,
                )
    show("Frozen model, pooled eligible windows and distinct starts", rows)
    loss = np.array(
        json.loads((t.R / "history.json").read_text())[c["selected"]]["loss"]
    )
    assert loss[:, 1].argmin() + 1 == c["epoch"]
    print(
        "Training and calibration loss at selected and last epoch",
        loss[[c["epoch"] - 1, -1]],
    )
    weekly = {}
    baseline = {}
    groups = {
        "time and timetable": range(7),
        "sensors": range(8, 12),
        "appliance history and state": [7, *range(12, 28)],
    }
    drops = {name: [] for name in groups}
    rng = np.random.default_rng(42)
    # These are retrospective diagnostics for a fixed configuration, not a new holdout.
    for week in range(6, 11):
        tr, cal, ix = (
            t.block(1, week - 2),
            t.block(week - 1, week - 1),
            t.block(week, week),
        )
        assert (
            t.t[tr].max() + 3600 < t.t[cal].min()
            and t.t[cal].max() + 3600 < t.t[ix].min()
        )
        wf, qf, _ = t.fit(spec, week - 1)
        p = t.predict(t.x[ix], wf)[1]
        weekly[week] = metrics(ix, p, qf)
        weekly[week]["train_F1"] = metrics(tr, t.predict(t.x[tr], wf)[1], qf)["F1"]
        wb, qb, _ = t.fit((0, (), True, 42), week - 1)
        baseline[week] = metrics(ix, t.predict(t.x[ix], wb)[1], qb)
        # Keep columns in each group together. This measures sensitivity only.
        for name, cols in groups.items():
            for _ in range(10):
                z = t.x[ix].copy()
                z[:, cols] = t.x[rng.permutation(ix)][:, cols]
                f = t.windows(ix, t.predict(z, wf)[1], qf).iloc[-1].f1
                drops[name].append(weekly[week]["F1"] - f)
    weekly["mean"] = pd.DataFrame(weekly).mean(axis=1).to_dict()
    weekly["logistic mean"] = pd.DataFrame(baseline).mean(axis=1).to_dict()
    show(
        "Expanding training, preceding week for calibration, next week for scoring",
        weekly,
    )
    print(
        "Mean window F1 decrease after within-week permutation",
        {k: round(float(np.mean(v)), 4) for k, v in drops.items()},
    )
    curve = {}
    prefix = t.basis(spec[0])
    z = np.maximum(0, t.x @ prefix[0] + prefix[1])
    cal, ix = t.block(9, 9), t.block(10, 10)
    for size in (1, 2, 4, 6, 8):
        tr = t.block(9 - size, 8)
        runs = []
        for seed in (42, 123, 2026):
            weights, _ = t.network(z, t.y, t.mask, tr, cal, spec[1], spec[2], seed)
            scores = t.predict(z, weights)[1]
            _, cut = t.evaluate(cal, scores[cal])
            runs.append([t.windows(u, scores[u], cut).iloc[-1].f1 for u in (tr, ix)])
        curve[size] = dict(
            train_F1=np.mean(runs, 0)[0],
            week10_F1=np.mean(runs, 0)[1],
            seed_sd=np.std(runs, 0)[1],
        )
    show(
        "Learning curve by training weeks ending week 8, calibration week 9, mean of three seeds",
        curve,
    )
    checksums()
    print("PASS frozen model and dataset checksums unchanged")


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Run without -O to enable assertions")
    with threadpool_limits(limits=1):
        audit()
