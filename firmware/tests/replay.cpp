#include "../final/features.h"
#include <cstdio>

int main(){
    History h[3]{};
    MotionHistory pir{};
    unsigned t, origin=0, last=0, code, plan, dark=0;
    while(scanf("%u %u %u",&t,&code,&plan)==3){
        if(!origin)origin=t;
        if(t!=last)pir.resumed=false;
        last=t;
        if(code<3){
            if(!h[code].append(t))return 1;
        }else if(code==3)pir.rise(t);
        else if(code==4)dark=plan;
        else{
            float x[28];
            hostelFeatures(x,h,origin,t,plan,dark,pir);
            for(float v:x)printf("%.9g ",v);
            puts("");
        }
    }
}
