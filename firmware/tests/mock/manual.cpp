#include <cassert>
#include "../../../firmware/final/main.cpp"
extern "C" void DebugLog(const char *s){fputs(s,stderr);}
void press(int j){
    pins[button[j]]=0;buttons(elapsed);buttons(elapsed+34);
    int old=pins[led[j]];
    buttons(elapsed+35);buttons(elapsed+80);
    assert(pins[led[j]]!=old);
    pins[button[j]]=1;buttons(elapsed+81);buttons(elapsed+118);elapsed+=120;
}
int main(){
    assert(clockProgressOk(100,108,8100)); // slow archive export
    assert(!clockProgressOk(100,108,250)); // sudden forward correction
    assert(!clockProgressOk(100,99,250));
    assert(!clockProgressOk(100,100,8000));
    assert(!clockProgressOk(100,0,8000));
    decltype(logbook) old{};
    old.origin=1798700000;
    old.polarity=2;
    for(auto &h:old.h){h.append(old.origin+1);h.append(old.origin+2);}
    store.putBytes("history",&old,offsetof(decltype(logbook),planDay));
    setup();assert(valid&&ai);
    assert(logbook.h[0].n==2 && logbook.h[1].n==2 && logbook.h[2].n==0);
    assert(logbook.polarity==2 && store.isKey("history") && store.isKey("hostel"));
    logbook.polarity=0;
    for(int j=0;j<3;j++){press(j);assert(manual[j]);press(j);assert(!manual[j]);}
    assert(logbook.polarity==0);
    pins[34]=1;calibrate('d');calibrate('b');assert(!logbook.polarity);
    pins[34]=0;calibrate('b');assert(logbook.polarity==2);
    auto first=nowSec;
    logbook={};restore();assert(valid&&logbook.h[2].n==2);
    int initial=writes;
    for(int k=1;k<=96*14;k++){
        pins[34]=(k%96)<24 || k%96>=72;
        if(k%4)motionLog.rise(first+900*k-5);
        tick(first+900*k);
    }
    assert(ai&&writes==initial&&!pins[33]);
    assert(bins==1344);
    // Every score must remain advisory, including scores above the kettle threshold.
    for(int j=0;j<3;j++){
        bool high=false;
        for(auto &v:hostelCases){
            float scores[3];
            assert(infer(v.x,scores));
            if(hostelMeetsThreshold(j,scores[j]))high=true;
        }
        assert(high && writes==initial);
    }
    // Incomplete sessions cannot acquire invented stop times at restart.
    logbook={};restore();press(2);assert(logbook.h[2].on());
    manual[2]=false;pins[33]=0;
    nowSec=first+86400*60;
    logbook={};restore();
    assert(valid&&!logbook.h[2].on()&&logbook.polarity==2);
    Wire.d[15]=128;
    loop();assert(!valid);
    ai=false;
    for(int j=0;j<3;j++){press(j);press(j);assert(!pins[led[j]]);}
    puts("PASS simulated GPIO, debounce, NVS restore, 1344 prediction ticks and all three above-threshold alerts without output writes, manual control after RTC and AI failure");
}
