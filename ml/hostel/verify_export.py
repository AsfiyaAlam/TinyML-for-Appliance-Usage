"""Compare embedded inference to frozen Python weights, without fitting."""

import subprocess
import os
import tempfile
from train import D, M, R, json, np, pd, Path, predict, hashlib

spec = json.loads((M / "config.json").read_text())
q = np.array(spec["thresholds"], dtype="f")
assert (
    hashlib.sha256((D / "opportunities.csv").read_bytes()).hexdigest()
    == spec["training_sha256"]
)
x = pd.read_csv(D / "opportunities.csv")[spec["inputs"]].to_numpy(dtype="f")
expected = predict(x, list(np.load(M / "weights.npz").values()))[1]
objs = sorted(Path(os.environ.get("OUT", "/tmp/c1-host")).glob("*.o"))
if not objs:
    raise SystemExit(
        "Run bash firmware/tests/test.sh to prepare the host library first"
    )
with tempfile.TemporaryDirectory() as temp:
    exe = Path(temp) / "test"
    subprocess.run(
        [
            "g++",
            "-std=c++17",
            "-O2",
            "-Iml/hostel/model",
            "-I.pio/libdeps/dashboard/Chirale_TensorFLowLite/src",
            "-Wl,--gc-sections",
            "ml/hostel/check_model.cpp",
            *objs,
            "-o",
            exe,
        ],
        check=True,
    )
    result = subprocess.run([exe], input=x.tobytes(), capture_output=True, check=True)
    y, decisions = np.split(
        np.frombuffer(result.stdout, dtype="f").reshape(len(x), 6), 2, axis=1
    )
stats = dict(
    rows=len(x),
    max_error=float(abs(y - expected).max()),
    raw_flips=int(((expected >= q) != (y >= q)).sum()),
    tolerant_flips=int(((expected >= q) != decisions).sum()),
    runtime=result.stderr.decode().strip(),
)
print(stats)
assert stats["max_error"] < 1e-6 and not stats["tolerant_flips"]
(R / "host.json").write_text(json.dumps(stats, indent=2))
