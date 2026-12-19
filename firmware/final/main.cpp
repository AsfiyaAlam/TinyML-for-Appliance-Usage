#include <Arduino.h>
#include <cstddef>
#include <Preferences.h>
#include <Wire.h>
#include <Chirale_TensorFlowLite.h>
#include "features.h"
#include "../dashboard/hostel_probe.h"
#include <time.h>

// No inference path writes outputs. Only explicit manual actions change LED state.
namespace {
constexpr int button[]={18,19,23},led[]={25,26,33},ldr=34,pir=27;
constexpr const char *label[]={"light","charger","kettle"};
struct Log {uint32_t origin;int polarity;History h[3];uint32_t planDay,departure;};
Log logbook{};
Preferences store;
bool valid,ai,bus,manual[3],pressed[3],raw[3],prevPir;
uint32_t changed[3],nowSec,previousTick,boot,lastPoll,lastAlert[3];
int bins;
MotionHistory motionLog;
bool forecastDue=true;
bool latestAlert[3];
unsigned departureToday(){return logbook.planDay==nowSec/86400?logbook.departure:0;}
bool hostelProbe(){
    ai=check();
    Serial.printf("HOSTEL %s cases=6 arena=%u\n",ai?"PASS":"FAIL",
                  ai?unsigned(engine->arena_used_bytes()):0);
    return ai;
}
void save();
int covered=-1;
// Sample both conditions explicitly. Until a successful pair, alerts stay inhibited.
void calibrate(char cmd){
    if(cmd=='d'){
        covered=digitalRead(ldr);
        Serial.println("Covered D0 sampled. Expose to bright light and send b.");
    }else if(cmd=='b'){
        if(covered<0 || digitalRead(ldr)==covered || !valid){
            Serial.println("Polarity unknown or unchanged. Adjust D0 and repeat d then b.");
            return;
        }
        logbook.polarity=covered+1;
        covered=-1;
        forecastDue=true;
        save();
        Serial.printf("Dark level=%d saved=%d\n",logbook.polarity-1,valid);
    }
}
int bcd(uint8_t n){return n%16>9 || n/16>9 ? -1 : n/16*10+n%16;}
const char *rtcState="not_read";
uint32_t clockSec(){
    uint8_t d[16];
    rtcState="bus_unavailable";
    if(!bus)return 0;
    rtcState="no_response_0x68";
    Wire.beginTransmission(0x68);
    Wire.write(uint8_t(0));
    if(Wire.endTransmission(false) || Wire.requestFrom(0x68,16)!=16)return 0;
    for(auto &v:d)v=Wire.read();
    if(d[15]&128){rtcState="oscillator_stopped";return 0;}
    rtcState="invalid_date";
    if(d[5]&128)return 0;
    int y=bcd(d[6]),m=bcd(d[5]),day=bcd(d[4]),hour=bcd(d[2]),minute=bcd(d[1]),sec=bcd(d[0]);
    if(d[2]&64){
        int h=bcd(d[2]&31);
        if(h<1||h>12)return 0;
        hour=h%12+((d[2]&32)?12:0);
    }
    if(y<24||m<1||m>12||day<1||day>31||hour<0||hour>23||minute<0||minute>59||sec<0||sec>59)return 0;
    tm date{};
    date.tm_year=100+y;date.tm_mon=m-1;date.tm_mday=day;
    date.tm_hour=hour;date.tm_min=minute;date.tm_sec=sec;
    time_t t=mktime(&date);
    if(t<=0||date.tm_mday!=day)return 0;
    rtcState="ok";
    return uint32_t(t);
}
void save(){
    if(valid && store.putBytes("hostel",&logbook,sizeof logbook)!=sizeof logbook){
        valid=false;
        Serial.println("storage failure, manual only");
    }
}
// Network transfers can block the loop for several seconds. Compare the RTC
// advance with elapsed uptime before classifying a delay as a clock jump.
bool clockProgressOk(uint32_t previous,uint32_t current,uint32_t elapsedMs){
    if(!current || current<previous)return false;
    uint32_t advance=current-previous, elapsedSeconds=elapsedMs/1000;
    return advance<=elapsedSeconds+5 && advance+2>=elapsedSeconds;
}
void restore(){
    if(!store.begin("c1predict",false))return;
    bool changedLog=false;
    bool legacy=!store.isKey("hostel") && store.isKey("history");
    if(legacy || store.isKey("hostel")){
        size_t bytes=legacy?offsetof(Log,planDay):sizeof logbook;
        if(store.getBytes(legacy?"history":"hostel",&logbook,bytes)!=bytes)return;
        if(legacy){
            // Preserve the original key, calibration and unchanged channels.
            logbook.h[2]={};
            logbook.planDay=logbook.departure=0;
            changedLog=true;
        }
        if(!logbook.origin || logbook.origin>nowSec)return;
        for(auto &h:logbook.h){
            if(h.n<0||h.n>160)return;
            for(int k=0;k<h.n;k++)if(h.e[k]>nowSec || h.e[k]<(k?h.e[k-1]:logbook.origin))return;
#if defined(RECOVER_LIGHT_START) && defined(RECOVER_LIGHT_END)
            // Complete only the specific interrupted session identified in a log.
            if(&h==&logbook.h[0] && h.on() && h.e[h.n-1]==RECOVER_LIGHT_START &&
               RECOVER_LIGHT_END<=nowSec && h.append(RECOVER_LIGHT_END))changedLog=true;
#endif
            // A reboot never restores ON outputs.
            if(h.on()){
                // Unknown power-off time. Discard this incomplete session.
                h.n--;
                changedLog=true;
            }
        }
    }else { if(!nowSec)return; logbook.origin=nowSec; changedLog=true; }
    if(logbook.polarity<0 || logbook.polarity>2)return;
    valid=true;
    if(changedLog)save();
}
#ifdef HOME_DASHBOARD
void recordEvent(const char *kind);
float liveScores[3];
uint32_t inferenceUs;
unsigned presses[3];
#endif
void setManual(int j,bool on,const char *source){
    if(manual[j]==on)return;
    manual[j]=on;forecastDue=true;
    digitalWrite(led[j],manual[j]?HIGH:LOW);
    Serial.printf("MANUAL %s=%d\n",label[j],manual[j]);
    if(valid){
        uint32_t actual=clockSec();
        if(!actual || actual<nowSec || !logbook.h[j].append(actual)){
            valid=false;
            Serial.println("history unavailable, manual only");
        }else {nowSec=actual;save();}
    }
#ifdef HOME_DASHBOARD
    if(!strcmp(source,"button"))presses[j]++;
    char kind[32];
    snprintf(kind,sizeof kind,"%s_%s_%s",source,label[j],on?"on":"off");
    recordEvent(kind);
#endif
}
void buttons(uint32_t ms){
    for(int j=0;j<3;j++){
        bool down=digitalRead(button[j])==LOW;
        if(down!=raw[j]){raw[j]=down;changed[j]=ms;}
        if(pressed[j]==down || ms-changed[j]<35)continue;
        pressed[j]=down;
        if(!down)continue;
        setManual(j,!manual[j],"button");
    }
}
void tick(uint32_t t){
    if(!valid||!ai||!logbook.polarity|| (manual[0]&&manual[1]&&manual[2]))return;
    float x[28],y[3];
    hostelFeatures(x,logbook.h,logbook.origin,t,departureToday(),
                   digitalRead(ldr)==logbook.polarity-1,motionLog);
    uint32_t before=micros();
    if(!infer(x,y)){ai=false;Serial.println("inference failed, manual only");return;}
    previousTick=t;
    bins++;
#ifdef HOME_DASHBOARD
    inferenceUs=micros()-before;
    memcpy(liveScores,y,sizeof liveScores);
#endif
    for(int j=0;j<3;j++){
        latestAlert[j]=!manual[j] && hostelMeetsThreshold(j,y[j]) && t-lastAlert[j]>=3600;
        if(latestAlert[j])lastAlert[j]=t;
        Serial.printf("%s p=%.6f threshold=%.6f state=%d alert=%d\n",label[j],
                      y[j],hostelThreshold[j],manual[j],latestAlert[j]);
    }
#ifdef HOME_DASHBOARD
    recordEvent("forecast");
#endif
}
void serviceForecast(uint32_t ms,bool rose){
    if(!valid||!ai||ms-boot<60000)return;
    static uint32_t checked=0;
    if(rose){
        motionLog.rise(nowSec);
        if(motionLog.resumed)forecastDue=true;
    }
    if(motionLog.rises[0]&&!motionLog.quiet&&nowSec-motionLog.rises[0]>=1200){
        motionLog.quiet=true;forecastDue=true;
    }
    if(checked!=nowSec){
        checked=nowSec;
        int sec=nowSec%86400;
        int until=int(departureToday()*60)-sec;
        if(sec==66600 || until==6600 || until==3000 || until==1200)forecastDue=true;
    }
    if(forecastDue && logbook.polarity && previousTick!=nowSec){
        forecastDue=false;
        tick(nowSec);
    }
    motionLog.resumed=false;
}
#ifdef HOME_DASHBOARD
#include "../dashboard/server.h"
#endif
}
void setup(){
    Serial.begin(115200);
    for(int j=0;j<3;j++){
        pinMode(button[j],INPUT_PULLUP);pinMode(led[j],OUTPUT);digitalWrite(led[j],LOW);
    }
    pinMode(pir,INPUT);pinMode(ldr,INPUT);
    setenv("TZ","UTC0",1);tzset(); // RTC fields already represent local wall time
    bus=Wire.begin(21,22);
    Wire.setTimeOut(30);
    nowSec=clockSec();
    restore();
    hostelProbe();
    if(!valid)Serial.println("RTC or NVS invalid. Manual only. Verify local time and restart.");
    Serial.println("Hostel | light, charger, kettle | predictions only | H self-test");
#ifdef HOME_DASHBOARD
    startDashboard();
#endif
    boot=millis();
}
void loop(){
    uint32_t ms=millis();
    buttons(ms);
    bool motion=digitalRead(pir);
    bool rose=motion&&!prevPir;
    prevPir=motion;
    static uint32_t lastAdvance;
    if(ms-lastPoll>=250 && valid){
        const uint32_t elapsedMs=ms-lastPoll;
        lastPoll=ms;
        auto current=clockSec();
        if(current!=nowSec || !lastAdvance)lastAdvance=ms;
        if(!clockProgressOk(nowSec,current,elapsedMs)||ms-lastAdvance>2500){
            valid=false;Serial.println("RTC discontinuity, manual only");
        }else{
            nowSec=current;

        }
    }
    static uint32_t report;
    if(ms-report>=5000){
        report=ms;
        Serial.printf("RTC_local_seconds=%lu D0=%d PIR=%d manual=%d%d%d history=%d AI=%d\n",
            (unsigned long)nowSec,digitalRead(ldr),digitalRead(pir),manual[0],manual[1],manual[2],valid,ai);
    }
    int cmd=Serial.available()?Serial.read():-1;
#ifdef HOME_DASHBOARD
    cmd=clockCommand(cmd);
#endif
    if(cmd=='d'||cmd=='b')calibrate(cmd);
    if(cmd=='v')hostelProbe();
#ifdef HOME_DASHBOARD
    serviceDashboard(cmd);
#endif
    serviceForecast(ms,rose);
    delay(2);
}
