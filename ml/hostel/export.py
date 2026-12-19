import sys, json
from pathlib import Path
import numpy as np
import pandas as pd

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / ".tools/ml-export"))
import flatbuffers
import tflite as t
from ai_edge_litert.interpreter import Interpreter

b = flatbuffers.Builder(4096)


def offsets(start, items):
    start(b, len(items))
    for elem in reversed(items):
        b.PrependUOffsetTRelative(elem)
    return b.EndVector()


def ints(items):
    return b.CreateNumpyVector(np.array(items, dtype=np.int32))


def buffer(data=None):
    v = b.CreateByteVector(data.tobytes()) if data is not None else None
    t.BufferStart(b)
    if v:
        t.BufferAddData(b, v)
    return t.BufferEnd(b)


buffers = [buffer()]
tensors = []
ops = []


def tensor(name, shape, data=None, scale=None, zero=0, kind=9):
    index = 0
    if data is not None:
        index = len(buffers)
        buffers.append(buffer(data))
    key = b.CreateString(name)
    dims = ints(shape)
    if scale is not None:
        sc = b.CreateNumpyVector(np.array([scale], dtype="f"))
        zp = b.CreateNumpyVector(np.array([zero], dtype="int64"))
        t.QuantizationParametersStart(b)
        t.QuantizationParametersAddScale(b, sc)
        t.QuantizationParametersAddZeroPoint(b, zp)
        quant = t.QuantizationParametersEnd(b)
    t.TensorStart(b)
    if scale is not None:
        t.TensorAddType(b, kind)
        t.TensorAddQuantization(b, quant)
    t.TensorAddName(b, key)
    t.TensorAddShape(b, dims)
    t.TensorAddBuffer(b, index)
    tensors.append(t.TensorEnd(b))
    return len(tensors) - 1


def operator(code, inputs, out, options=None):
    src, dst = ints(inputs), ints([out])
    t.OperatorStart(b)
    t.OperatorAddOpcodeIndex(b, code)
    t.OperatorAddInputs(b, src)
    t.OperatorAddOutputs(b, dst)
    if options:
        t.OperatorAddBuiltinOptionsType(b, t.BuiltinOptions.FullyConnectedOptions)
        t.OperatorAddBuiltinOptions(b, options)
    ops.append(t.OperatorEnd(b))


from train import M, R, D, predict

spec = json.loads((M / "config.json").read_text())
names = spec["inputs"]
w = list(np.load(M / "weights.npz").values())
q = np.array(spec["thresholds"], dtype="f")
frame = pd.read_csv(D / "opportunities.csv")
x = frame.loc[frame.week == 10, names].to_numpy(dtype="f")
acts, expected = predict(x, w)
quantized = "int8" in sys.argv


def scale(a):
    return float(max(abs(a.min()), abs(a.max()), 1e-9) / 127) if quantized else None


def pack(a, s, dtype="int8"):
    return (
        np.rint(a / s).clip(np.iinfo(dtype).min, np.iinfo(dtype).max).astype(dtype)
        if quantized
        else a.astype("f")
    )


sx = scale(x)
prev = tensor("inputs", [1, len(names)], scale=sx)
for i in range(len(w) // 2):
    a, c = w[2 * i : 2 * i + 2]
    sw = scale(a)
    sb = sx * sw if quantized else None
    weights = tensor("weights" + str(i), a.T.shape, pack(a.T, sw), sw)
    bias = tensor("bias" + str(i), c.shape, pack(c, sb, "int32"), sb, kind=2)
    sx = scale(acts[i] @ a + c)
    dest = tensor("dense" + str(i), [1, len(c)], scale=sx)
    t.FullyConnectedOptionsStart(b)
    if i < len(w) // 2 - 1:
        t.FullyConnectedOptionsAddFusedActivationFunction(
            b, t.ActivationFunctionType.RELU
        )
    operator(0, [prev, weights, bias], dest, t.FullyConnectedOptionsEnd(b))
    prev = dest
out = tensor("scores", [1, 3], scale=1 / 256 if quantized else None, zero=-128)
operator(1, [prev], out)
tv = offsets(t.SubGraphStartTensorsVector, tensors)
ov = offsets(t.SubGraphStartOperatorsVector, ops)
inputs, outputs = ints([0]), ints([out])
t.SubGraphStart(b)
t.SubGraphAddInputs(b, inputs)
t.SubGraphAddOutputs(b, outputs)
t.SubGraphAddTensors(b, tv)
t.SubGraphAddOperators(b, ov)
graphs = offsets(t.ModelStartSubgraphsVector, [t.SubGraphEnd(b)])
codes = []
for code in [t.BuiltinOperator.FULLY_CONNECTED, t.BuiltinOperator.LOGISTIC]:
    t.OperatorCodeStart(b)
    if quantized:
        t.OperatorCodeAddVersion(b, 4 if code == 9 else 2)
    t.OperatorCodeAddBuiltinCode(b, code)
    t.OperatorCodeAddDeprecatedBuiltinCode(b, code)
    codes.append(t.OperatorCodeEnd(b))
cv = offsets(t.ModelStartOperatorCodesVector, codes)
bv = offsets(t.ModelStartBuffersVector, buffers)
t.ModelStart(b)
t.ModelAddVersion(b, 3)
t.ModelAddSubgraphs(b, graphs)
t.ModelAddOperatorCodes(b, cv)
t.ModelAddBuffers(b, bv)
b.Finish(t.ModelEnd(b), file_identifier=b"TFL3")
data = bytes(b.Output())
it = Interpreter(model_content=data, num_threads=1)
it.allocate_tensors()

result = []
for row in pack(x, scale(x)):
    it.set_tensor(0, row[None, :])
    it.invoke()
    result.append(it.get_tensor(out)[0])
result = np.array(result)
if quantized:
    result = (result.astype(float) + 128) / 256
error = abs(result - expected)
if not quantized:
    assert error.max() < 1e-5
tag = "int8" if quantized else "float"
stats = dict(
    bytes=len(data),
    rows=len(x),
    max_error=float(error.max()),
    mae=float(error.mean()),
    decision_flips=int(((result >= q) != (expected >= q)).sum()),
    ops=[op["op_name"] for op in it._get_ops_details()],
    tensors=[
        dict(
            name=d["name"],
            shape=d["shape"].tolist(),
            dtype=d["dtype"].__name__,
            quant=d["quantization"],
        )
        for d in it.get_input_details() + it.get_output_details()
    ],
)
if not quantized:
    stats["tolerant_flips"] = int(((result >= q - 1e-6) != (expected >= q)).sum())
print(stats)
(R / f"{tag}.json").write_text(json.dumps(stats, indent=2))
(M / f"{tag}.tflite").write_bytes(data)
if not quantized:
    header = (
        "#pragma once\n#include <stdint.h>\nalignas(16) static const uint8_t hostelModel[]={"
        + ",".join(map(str, data))
        + "};\n"
    )
    header += (
        "constexpr float hostelThreshold[]={"
        + ",".join(str(float(v)) + "f" for v in q)
        + "};\n"
    )
    header += "inline bool hostelMeetsThreshold(unsigned j,float score){return j<3 && score>=hostelThreshold[j]-1e-6f;}\n"
    (M / "hostel_model.h").write_text(header)
