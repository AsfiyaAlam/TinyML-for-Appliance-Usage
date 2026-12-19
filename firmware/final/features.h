#pragma once
#include "history.h"

// Local wall-clock seconds. Match ml/hostel/events/build.py in schema order.
struct MotionHistory {
    uint32_t rises[10]={};
    bool resumed=false,quiet=false;
    void rise(uint32_t now){
        resumed=!rises[0] || now-rises[0]>=300;
        quiet=false;
        for(int k=9;k>0;k--)rises[k]=rises[k-1];
        rises[0]=now;
    }
};
inline float ageFraction(uint32_t t,uint32_t last,uint32_t cap){
    return last && t-last<cap ? float(t-last)/cap : 1.f;
}
inline void hostelFeatures(float *x,const History *hist,uint32_t origin,uint32_t t,
                           unsigned departureMinute,bool dark,const MotionHistory &pir){
    constexpr uint32_t day=86400;
    constexpr double tau=6.283185307179586;
    const uint32_t sec=t%day, days=t/day-origin/day;
    double angle=tau*sec/day,weekday=tau*((t/day+3)%7)/7;
    x[0]=sin(angle);x[1]=cos(angle);x[2]=sin(weekday);x[3]=cos(weekday);
    x[4]=(t/day+3)%7>=5;
    x[5]=departureMinute!=0;
    const int delta=int(departureMinute*60)-int(sec);
    x[6]=departureMinute && delta>=0 && delta<10800 ? 1.f-delta/10800.f : 0.f;
    x[7]=0;
    x[8]=dark;
    x[9]=ageFraction(t,pir.rises[0],7200);
    unsigned pulses=0;
    for(auto r:pir.rises)if(r && t-r<900)pulses++;
    x[10]=pulses/10.f;
    x[11]=pir.resumed;
    const unsigned historyDays=days<7?days:7;
    x[12]=historyDays/7.f;
    for(int j=0;j<3;j++){
        const History &h=hist[j];
        const int base=13+5*j;
        const uint32_t start=h.n?h.e[((h.n-1)/2)*2]:0;
        const uint32_t stop=h.n>=2?h.e[(h.n/2)*2-1]:0;
        if(j==2)x[7]=start>=t-sec+4*3600;
        x[base]=h.on();
        x[base+1]=ageFraction(t,start,day);
        x[base+2]=ageFraction(t,stop,day);
        unsigned n=0,hits=0;
        for(int k=0;k<h.n;k+=2)if(t-h.e[k]<day)n++;
        for(unsigned d=1;d<=historyDays;d++){
            const auto anchor=t-d*day;
            for(int k=0;k<h.n;k+=2)if(h.e[k]>anchor && h.e[k]<=anchor+3600){hits++;break;}
        }
        x[base+3]=n>=5?1.f:n/5.f;
        x[base+4]=historyDays?float(hits)/historyDays:0.f;
    }
}
