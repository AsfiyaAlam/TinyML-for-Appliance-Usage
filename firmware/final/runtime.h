#pragma once
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "../../ml/hostel/model/hostel_model.h"
#include <cmath>
#include <cstring>
alignas(16) static uint8_t arena[12288];
static tflite::MicroInterpreter* engine;
static bool setupEngine(){
    auto m=tflite::GetModel(hostelModel);
    static tflite::MicroMutableOpResolver<2> resolver;
    if(m->version()!=TFLITE_SCHEMA_VERSION || resolver.AddFullyConnected()!=kTfLiteOk ||
       resolver.AddLogistic()!=kTfLiteOk) return false;
    static tflite::MicroInterpreter runner(m,resolver,arena,sizeof(arena));
    engine=&runner;
    if(engine->AllocateTensors()!=kTfLiteOk)return false;
    auto x=engine->input(0),y=engine->output(0);
    return x->type==kTfLiteFloat32 && y->type==kTfLiteFloat32 &&
      x->dims->size==2 && x->dims->data[0]==1 && x->dims->data[1]==28 &&
      y->dims->size==2 && y->dims->data[0]==1 && y->dims->data[1]==3;
}
static bool infer(const float* x,float* y){
    memcpy(engine->input(0)->data.f,x,28*sizeof(float));
    if(engine->Invoke()!=kTfLiteOk)return false;
    memcpy(y,engine->output(0)->data.f,3*sizeof(float));
    for(int j=0;j<3;j++)if(!std::isfinite(y[j]) || y[j]<0 || y[j]>1)return false;
    return true;
}
static bool initialize(){
    static const bool ok=setupEngine();
    return ok;
}
