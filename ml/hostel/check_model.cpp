// Native TFLite Micro smoke test for the hostel header, independent of the dashboard.
#include <cstdio>
#include <cstring>
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "hostel_model.h"

extern "C" void DebugLog(const char *s) { fputs(s, stderr); }
int main() {
    alignas(16) static uint8_t arena[12288];
    tflite::MicroMutableOpResolver<2> ops;
    if (ops.AddFullyConnected()!=kTfLiteOk || ops.AddLogistic()!=kTfLiteOk) return 1;
    tflite::MicroInterpreter engine(tflite::GetModel(hostelModel), ops, arena, sizeof arena);
    if (engine.AllocateTensors()!=kTfLiteOk) return 2;
    auto in=engine.input(0), out=engine.output(0);
    if (in->type!=kTfLiteFloat32 || out->type!=kTfLiteFloat32 ||
        in->bytes!=28*sizeof(float) || out->bytes!=3*sizeof(float)) return 3;
    while (fread(in->data.f,sizeof(float),28,stdin)==28) {
        if (engine.Invoke()!=kTfLiteOk) return 4;
        if (fwrite(out->data.f,sizeof(float),3,stdout)!=3) return 5;
        float decisions[3];
        for (unsigned j=0;j<3;++j) decisions[j]=hostelMeetsThreshold(j,out->data.f[j]);
        if (fwrite(decisions,sizeof(float),3,stdout)!=3) return 6;
    }
    fprintf(stderr,"Host arena usage %zu bytes\n",engine.arena_used_bytes());
}
