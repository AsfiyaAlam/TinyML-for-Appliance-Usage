#pragma once
#include "page.h"


// All handlers run on the Arduino loop, sharing the same debouncer and history.
WebServer web(80);
char ssid[28];
#if __has_include("secrets.h")
#include "secrets.h"
static_assert(sizeof wifiKey >= 9 && sizeof wifiKey <= 64, "Use 8 to 63 Wi-Fi password characters");
static_assert(sizeof token > 1 && sizeof token <= 17, "Use 1 to 16 dashboard key characters");
#else
char wifiKey[17], token[17];
#endif
#if __has_include("secrets.station.h")
#include "secrets.station.h"
#define HOME_STATION
#endif
#ifdef HOME_STATION
static_assert(sizeof stationName>1 && sizeof stationName<=33, "Invalid SSID length");
static_assert(sizeof stationPassword>=9 && sizeof stationPassword<=64, "Invalid WPA2 password length");
uint32_t stationAttempt;
String stationIP;
void reportStation(){
    if(stationIP.length())Serial.printf("Campus dashboard: http://%s/\n",stationIP.c_str());
    else Serial.printf("Campus Wi-Fi pending, status=%d. Hotspot available.\n",int(WiFi.status()));
}
void serviceStation(){
    static uint32_t polled;
    const uint32_t ms=millis();
    if(ms-polled<1000)return;
    polled=ms;
    if(WiFi.status()==WL_CONNECTED){
        String ip=WiFi.localIP().toString();
        if(ip!="0.0.0.0" && ip!=stationIP){stationIP=ip;reportStation();}
        stationAttempt=ms;
    }else{
        if(stationIP.length()){
            stationIP="";
            reportStation();
        }
        if(ms-stationAttempt>=30000){
            stationAttempt=ms;
            WiFi.reconnect();
        }
    }
}
#else
const String stationIP;
#endif
bool mounted, logError, restarting;
uint32_t restartAt, signalSince, lastSample, lastSave;
int signalRaw=-1, signalStable=-1;
unsigned transitions, pulses;
constexpr unsigned capacity=48;
constexpr char columns[]="uptime_s,local_time,event,d0,pir,light,charger,kettle,pir_rises,d0_changes,light_score,charger_score,kettle_score,alerts\n";
char rows[capacity][144];
unsigned entries;
String pending;
const char *activeFile="/hostel.csv", *archiveFile="/hostel-prev.csv";
// Cache filesystem scans between writes so dashboard polling stays cheap.
struct LogUsage {
    unsigned total=0,used=0,current=0,previous=0;
    bool dirty=true;
    unsigned fileBytes(const char *path){
        if(!LittleFS.exists(path))return 0;
        File f=LittleFS.open(path,"r");
        if(!f){logError=true;return 0;}
        unsigned size=f.size();
        f.close();
        return size;
    }
    void refresh(){
        if(!mounted||!dirty)return;
        total=LittleFS.totalBytes();
        used=LittleFS.usedBytes();
        current=fileBytes(activeFile);
        previous=fileBytes(archiveFile);
        dirty=false;
    }
} usage;
unsigned dropped=0;
void flushLog(){
    if(!mounted || !pending.length())return;
    usage.dirty=true;
    if(LittleFS.exists(activeFile)){
        File current=LittleFS.open(activeFile,"r");
        if(!current){logError=true;return;}
        bool rotate=current.size()+pending.length()>256*1024;
        current.close();
        // Keep the first archive until the owner has exported it.
        if(rotate && !LittleFS.exists(archiveFile)){
            if(!LittleFS.rename(activeFile,archiveFile)){logError=true;return;}
        }
    }
    File out=LittleFS.open(activeFile,"a");
    if(!out){logError=true;return;}
    if(!out.size() && out.print(columns)!=strlen(columns)){logError=true;return;}
    size_t n=out.print(pending);
    out.close();
    logError=n!=pending.length();
    pending.remove(0,n);
    lastSave=millis();
}
void localTimeText(uint32_t sec,char *text){
    if(!sec){text[0]=0;return;}
    time_t t=sec;
    tm fields{};
    gmtime_r(&t,&fields);
    strftime(text,21,"%Y-%m-%d %H:%M:%S",&fields);
}
void recordEvent(const char *kind){
    char stamp[21],scores[48]=",,,";
    localTimeText(valid?nowSec:0,stamp);
    if(!strcmp(kind,"forecast")){
        snprintf(scores,sizeof scores,"%.5f,%.5f,%.5f,%d%d%d",liveScores[0],liveScores[1],liveScores[2],
            latestAlert[0],latestAlert[1],latestAlert[2]);
    }
    char *row=rows[entries++%capacity];
    snprintf(row,sizeof rows[0],"%lu,%s,%s,%d,%d,%d,%d,%d,%u,%u,%s",
        (unsigned long)(millis()/1000),stamp,kind,digitalRead(ldr),digitalRead(pir),
        manual[0],manual[1],manual[2],pulses,transitions,scores);
    if(!mounted)return;
    // Keep live transitions in RAM. Bound sensor flash writes near a noisy threshold.
    static uint32_t lastSensorWrite[2];
    int index=!strncmp(kind,"pir_",4)?0:
        (!strcmp(kind,"ldr_high")||!strcmp(kind,"ldr_low"))?1:-1;
    if(index>=0){
        uint32_t ms=millis();
        if(lastSensorWrite[index] && ms-lastSensorWrite[index]<5000)return;
        lastSensorWrite[index]=ms;
    }
    if(pending.length()+strlen(row)+1>4096)flushLog();
    if(pending.length()+strlen(row)+1>4096){logError=true;dropped++;return;}
    pending+=row;
    pending+='\n';
    if(pending.length()>=2048 || !strcmp(kind,"forecast") ||
       !strncmp(kind,"button_",7) || !strncmp(kind,"web_",4))flushLog();
}
void observeSensors(){
    uint32_t ms=millis();
    int value=digitalRead(ldr);
    if(value!=signalRaw){
        if(signalRaw>=0)transitions++;
        signalRaw=value;
        signalSince=ms;
    }
    if(value!=signalStable && ms-signalSince>=30){
        signalStable=value;forecastDue=true;
        recordEvent(value?"ldr_high":"ldr_low");
    }
    static bool priorMotion;
    if(prevPir!=priorMotion){
        priorMotion=prevPir;
        if(ms-boot>=60000){
            if(prevPir)pulses++;
            recordEvent(prevPir?"pir_high":"pir_low");
        }
    }
    if(ms-lastSample>=900000){lastSample=ms;recordEvent("sample");}
    if(ms-lastSave>=300000){lastSave=ms;flushLog();}
}
bool authorized(){
    web.sendHeader("Cache-Control","no-store");
    if(web.header("X-Home-Key")==token)return true;
    web.send(401,"text/plain","Enter the dashboard key printed on Serial.");
    return false;
}
void statusPage(){
    if(!authorized())return;
    char timeText[21],tickText[21];
    localTimeText(nowSec,timeText);
    localTimeText(previousTick,tickText);
    uint32_t age=millis()-boot;
    String json;
    usage.refresh();
    json.reserve(9400);
    char head[850];
    snprintf(head,sizeof head,
        "{\"ssid\":\"%s\",\"stationIP\":\"%s\",\"clients\":%u,\"uptime\":%lu,\"heap\":%u,\"minHeap\":%u,"
        "\"time\":\"%s\",\"valid\":%d,\"d0\":%d,\"changes\":%u,\"dark\":%d,\"covered\":%d,"
        "\"pir\":%d,\"warm\":%lu,\"pulses\":%u,\"ai\":%d,\"tick\":\"%s\",\"us\":%u,"
        "\"days\":%u,\"bins\":%d,\"departure\":%u,\"storage\":%d,\"archive\":%d,"
        "\"flashTotal\":%u,\"flashUsed\":%u,\"currentBytes\":%u,\"archiveBytes\":%u,"
        "\"pendingBytes\":%u,\"ramLimit\":%u,\"dropped\":%u,\"devices\":[",
        ssid,stationIP.c_str(),unsigned(WiFi.softAPgetStationNum()),(unsigned long)(age/1000),
        unsigned(ESP.getFreeHeap()),unsigned(ESP.getMinFreeHeap()),timeText,valid,
        digitalRead(ldr),transitions,logbook.polarity-1,covered,digitalRead(pir),
        (unsigned long)(age>=60000?0:60-age/1000),pulses,ai,tickText,unsigned(inferenceUs),
        valid?unsigned((nowSec-logbook.origin)/86400):0,bins,departureToday(),logError?-1:int(mounted),
        usage.previous>0,usage.total,usage.used,usage.current,usage.previous,
        unsigned(pending.length()),capacity,dropped);
    json+=head;
    for(int j=0;j<3;j++){
        snprintf(head,sizeof head,"%s{\"on\":%d,\"pressed\":%d,\"presses\":%u,\"edges\":%d,\"score\":%.5f,\"threshold\":%.5f,\"alert\":%d}",
          j?",":"",manual[j],pressed[j],presses[j],logbook.h[j].n,liveScores[j],hostelThreshold[j],
          valid && previousTick && latestAlert[j] && !manual[j]);
        json+=head;
    }
    json+="],\"events\":[";
    for(unsigned i=0;i<entries && i<capacity;i++){
        if(i)json+=',';
        json+='"';json+=rows[(entries-1-i)%capacity];json+='"';
    }
    json+="]}";
    web.send(200,"application/json",json);
}
uint8_t packed(int x){return (x/10)*16+x%10;}
bool setClock(const String &arg){
    if(!bus||manual[0]||manual[1]||manual[2])return false;
    if(arg.length()!=10)return false;
    for(char c:arg)if(c<'0'||c>'9')return false;
    time_t local=strtoll(arg.c_str(),nullptr,10)+18000;
    tm t{};
    if(!gmtime_r(&local,&t)||t.tm_year<124||t.tm_year>199)return false;
    if(logbook.origin>local)return false;
    for(auto &h:logbook.h)
        if(h.n<0||h.n>160||(h.n && h.e[h.n-1]>local))return false;
    uint8_t data[]={0,packed(t.tm_sec),packed(t.tm_min),packed(t.tm_hour),packed(t.tm_wday+1),
                    packed(t.tm_mday),packed(t.tm_mon+1),packed(t.tm_year-100)};
    Wire.beginTransmission(0x68);Wire.write(data,sizeof data);
    if(Wire.endTransmission())return false;
    Wire.beginTransmission(0x68);Wire.write(uint8_t(15));
    if(Wire.endTransmission(false)||Wire.requestFrom(0x68,1)!=1)return false;
    int status=Wire.read();
    Wire.beginTransmission(0x68);Wire.write(uint8_t(15));Wire.write(uint8_t((status&8)|3));
    if(Wire.endTransmission())return false;
    auto actual=clockSec();
    if(actual<local||actual>local+1)return false;
    nowSec=actual;
    return true;
}
// Consume a complete SET line before dispatching one-character commands.
int clockCommand(int cmd){
    static char line[15];
    static size_t n;
    static uint32_t started;
    if(n && millis()-started>2000)n=0;
    if(!n && cmd!='S')return cmd;
    if(!n)started=millis();
    if(cmd<0||cmd=='\r')return -1;
    if(cmd!='\n'){
        if(n<sizeof line)line[n++]=char(cmd);
        return -1;
    }
    bool ok=false;
    if(n==14&&!strncmp(line,"SET ",4)&&!restarting){
        line[14]=0;
        ok=setClock(String(line+4));
    }
    n=0;
    if(ok){
        recordEvent("rtc_sync");flushLog();
        restarting=true;restartAt=millis()+600;
    }
    Serial.println(ok?"SYNC OK":"SYNC FAILED");
    return -1;
}
void diagnostics(){
    static Log saved;
    bool match=valid && store.getBytes("hostel",&saved,sizeof saved)==sizeof saved &&
        !memcmp(&saved,&logbook,sizeof saved);
    unsigned bytes=0;
    if(mounted && LittleFS.exists(activeFile)){
        File f=LittleFS.open(activeFile,"r");
        if(f){bytes=f.size();f.close();}
    }
    Serial.printf("HEALTH rtc=%s local=%lu history=%d nvs_match=%d origin=%lu edges=%d,%d,%d flash=%d bytes=%u pending=%u dark=%d heap=%u\n",
        rtcState,(unsigned long)nowSec,valid,match,(unsigned long)logbook.origin,
        logbook.h[0].n,logbook.h[1].n,logbook.h[2].n,logError?-1:int(mounted),bytes,
        unsigned(pending.length()),logbook.polarity-1,unsigned(ESP.getFreeHeap()));
}
#ifdef ARDUINO
// Initialize only an entirely erased log partition. Refuse unknown contents.
bool blankLogPartition(){
    auto part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
    if(!part||part->encrypted||part->size%512)return false;
    uint8_t buf[512];
    for(size_t i=0;i<part->size;i+=sizeof buf){
        if(esp_partition_read(part,i,buf,sizeof buf)!=ESP_OK)return false;
        for(auto b:buf)if(b!=0xff)return false;
        if(i%65536==0)delay(1);
    }
    return true;
}
#endif
// Read-only model check. Run in the same loop as live inference, but never
// change the forecast, cooldowns, physical outputs, or recorded room history.
void verifyScenario(){
    if(!authorized())return;
    if(!ai){web.send(503,"text/plain","Model unavailable");return;}
    const String values=web.arg("features");
    const char *cursor=values.c_str();
    float x[28],y[3];
    for(unsigned i=0;i<28;i++){
        char *end=nullptr;
        x[i]=strtof(cursor,&end);
        if(end==cursor || !std::isfinite(x[i]) || x[i]<(i<4?-1.f:0.f) ||
           x[i]>1.f || *end!=(i<27?',':'\0')){
            web.send(400,"text/plain","Invalid scenario inputs");return;
        }
        cursor=end+1;
    }
    if(!infer(x,y)){web.send(503,"text/plain","Inference failed");return;}
    char response[90];
    snprintf(response,sizeof response,"[%.8f,%.8f,%.8f]",y[0],y[1],y[2]);
    web.send(200,"application/json",response);
}
void action(){
    if(!authorized())return;
    String op=web.arg("op");
    auto fail=[](const char *reason){web.send(409,"text/plain",reason);};
    if(op=="departure"){
        String choice=web.arg("minute");
        if(!valid || (choice!="0" && choice!="470" && choice!="580"))return fail("Check clock and departure.");
        logbook.planDay=nowSec/86400;
        logbook.departure=unsigned(atoi(choice.c_str()));
        save();
        if(!valid)return fail("Schedule could not be saved.");
        forecastDue=true;
        recordEvent(logbook.departure==470?"plan_0750":logbook.departure==580?"plan_0940":"plan_none");
    }else if(op=="led"){
        String id=web.arg("id"),on=web.arg("on");
        if(id.length()!=1||id[0]<'0'||id[0]>'2'||(on!="0"&&on!="1"))return fail("Invalid channel");
        setManual(id[0]-'0',on=="1","web");
    }else if(op=="off"){
        for(int j=0;j<3;j++)setManual(j,false,"web");
    }else if(op=="d"||op=="b"){
        if(!valid)return fail("Restore the RTC and history first.");
        if(millis()-signalSince<100||digitalRead(ldr)!=signalStable)return fail("Wait for steady D0.");
        if(op=="b" && covered<0)return fail("Sample covered first.");
        if(op=="b" && covered==signalStable)return fail("D0 unchanged. Adjust the module threshold and try again.");
        calibrate(op[0]);
        if(!valid || (op=="b" && covered>=0))return fail("Calibration failed. Check D0 and storage.");
        recordEvent(op=="d"?"ldr_covered":"ldr_calibrated");
    }else if(op=="rtc"){
        if(!setClock(web.arg("epoch")))return fail("Clock sync failed. Turn all LEDs off and check the DS3231 and date.");
        recordEvent("rtc_sync");flushLog();
        restarting=true;restartAt=millis();
        web.send(200,"text/plain","Clock set to Karachi time. Reconnect after restart.");return;
    }else if(op=="check"){
        if(!ai)return fail("Model unavailable. Check Serial.");
        ai=check();
        if(!ai){
            recordEvent("model_fail");
            return fail("Hostel self-test failed. Manual controls remain available.");
        }
        recordEvent("model_pass");
        web.send(200,"text/plain","6 reference cases passed. No LEDs changed.");return;
    }else if(op=="save"){
        if(!mounted)return fail("Flash log unavailable. See storage setup.");
        flushLog();
        if(logError)return fail("Flash write failed.");
    }else return fail("Unknown action");
    web.send(200,"text/plain",valid?"Done":"Manual only. Check RTC and history.");
}
void download(bool previous){
    if(!authorized())return;
    web.sendHeader("Content-Disposition","attachment; filename=home.csv");
    if(!mounted && !previous){
        String csv=columns;
        unsigned n=entries<capacity?entries:capacity;
        for(unsigned i=0;i<n;i++){csv+=rows[(entries-n+i)%capacity];csv+='\n';}
        web.send(200,"text/csv",csv);return;
    }
    flushLog();
    if(!mounted){web.send(503,"text/plain","Storage unavailable");return;}
    File f=LittleFS.open(previous?archiveFile:activeFile,"r");
    if(!f){web.send(404,"text/plain","Log unavailable");return;}
    web.streamFile(f,"text/csv");
    f.close();
}
void printAccess(){
    Serial.printf("\nDashboard Wi-Fi: %s\nWi-Fi password: %s\nDashboard key: %s\nOpen http://%s/\n",
                  ssid,wifiKey,token,WiFi.softAPIP().toString().c_str());
}
void startDashboard(){
    mounted=LittleFS.begin(false);
    pending.reserve(4096);
    WiFi.persistent(false);
#ifdef HOME_STATION
    WiFi.mode(WIFI_AP_STA);
#else
    WiFi.mode(WIFI_AP);
#endif
    snprintf(ssid,sizeof ssid,"SmartHome-%06X",unsigned(ESP.getEfuseMac()&0xffffff));
#if !__has_include("secrets.h")
    Preferences access;
    bool ready=access.begin("home-access",false);
    auto key=[&](const char *name,char *dst){
        if(ready && access.getString(name,"").length()==16){
            access.getString(name,dst,17);return;
        }
        snprintf(dst,17,"%08X%08X",unsigned(esp_random()),unsigned(esp_random()));
        if(ready)access.putString(name,dst);
    };
    key("wifi",wifiKey);key("admin",token);
    if(ready)access.end();
#endif
    if(!WiFi.softAP(ssid,wifiKey)){Serial.println("Wi-Fi AP failed");return;}
#ifdef HOME_STATION
    WiFi.setMinSecurity(WIFI_AUTH_WPA2_PSK);
    WiFi.setAutoReconnect(true);
    stationAttempt=millis();
    WiFi.begin(stationName,stationPassword);
#endif
    const char *headers[]={"X-Home-Key"};
    web.collectHeaders(headers,1);
    web.on("/",HTTP_GET,[](){
        web.sendHeader("X-Frame-Options","DENY");
        web.sendHeader("Cache-Control","no-store");
        web.send_P(200,"text/html; charset=utf-8",page);
    });
    web.on("/status",HTTP_GET,statusPage);
    web.on("/model",HTTP_GET,[](){
        if(authorized())web.send_P(200,"application/octet-stream",
            reinterpret_cast<const char*>(hostelModel),sizeof hostelModel);
    });
    web.on("/verify",HTTP_POST,verifyScenario);
    web.on("/action",HTTP_POST,action);
    web.on("/log",HTTP_GET,[](){download(false);});
    web.on("/archive",HTTP_GET,[](){download(true);});
    web.begin();
    printAccess();
    recordEvent("boot");
}
void serviceDashboard(int cmd){
    if(restarting){
        if(millis()-restartAt>600)ESP.restart();
        return;
    }
#ifdef HOME_STATION
    serviceStation();
    if(cmd=='?' || cmd=='N')reportStation();
#endif
    if(cmd=='?')printAccess();
    if(cmd=='I')diagnostics();
    if(cmd=='W'){flushLog();diagnostics();}
#ifdef ARDUINO
    if(cmd=='L'&&!mounted){
        if(blankLogPartition()){
            mounted=LittleFS.format() && LittleFS.begin(false);
            if(mounted){recordEvent("log_start");flushLog();}
        }else Serial.println("Log initialization refused: partition nonblank or unreadable");
        diagnostics();
    }
#endif
    if(cmd=='H')hostelProbe();
    // Only physical USB can authorize initial filesystem formatting.
    static bool armed;
    static uint32_t armTime;
    if(!mounted && cmd=='F'){
        if(armed && millis()-armTime<10000){
            armed=false;
            mounted=LittleFS.format() && LittleFS.begin(false);
            Serial.println(mounted?"Flash logging enabled":"Flash log unavailable");
            recordEvent("log_start");
        }else{
            armed=true;armTime=millis();
            Serial.println("Send F again within 10s to ERASE the filesystem partition and initialize logs.");
        }
    }
    static bool historyAvailable=valid;
    if(historyAvailable!=valid){
        historyAvailable=valid;
        recordEvent(valid?"history_ready":"history_failed");
    }
    observeSensors();
    web.handleClient();
}
