#include <cassert>
#include <string>
#include <map>
#include <cstdio>
#define HOME_DASHBOARD
#define PROGMEM
enum{HTTP_GET,HTTP_POST,WIFI_AP,WIFI_AP_STA,WIFI_AUTH_WPA2_PSK,WL_CONNECTED};
struct String:std::string{
 using std::string::string;
 void remove(int start,int n){erase(start,n);}
};
struct File {
 static inline String contents;
 operator bool(){return true;}
 int size(){return contents.size();}
 void close(){}
 size_t print(String v){contents+=v;return v.size();}
};
struct FS {
 unsigned totalBytes(){return 1441792;}
 unsigned usedBytes(){return 8192+File::contents.size();}
 bool formatted=false; bool begin(bool){return formatted;}
 bool exists(String){return File::contents.size();}
 bool format(){formatted=true;return true;}
 File open(String,String){return File();}
 void remove(String){}
 bool rename(String,String){return true;}
} LittleFS;
struct WebServer{
 WebServer(int){}
 void collectHeaders(const char**,int){}
 template<class T> void on(String,int,T){}
 int code;
 String reply,auth;
 std::map<String,String> args;
 void begin(){}
 void handleClient(){}
 void sendHeader(String,String){}
 void send(int n,String,String s){code=n;reply=s;}
 void send_P(int,String,String){}
 void send_P(int,const char*,const char*,size_t){}
 void streamFile(File f,String){reply=f.contents;}
 String header(String){return auth;}
 String arg(String k){return args[k];}
};
struct Network {
 String password;
 int state=0, retries=0, selectedMode=-1;
 bool automatic=false;
 void setMinSecurity(int security){assert(security==WIFI_AUTH_WPA2_PSK);}
 void setAutoReconnect(bool enable){automatic=enable;}
 void begin(const char *name,const char *pass){assert(*name && *pass);}
 void reconnect(){retries++;}
 int status(){return state;}
 Network localIP(){return *this;}
 bool softAP(String,String pass){password=pass;return true;}
 unsigned softAPgetStationNum(){return 1;}
 void persistent(bool){}
 void mode(int mode){selectedMode=mode;}
 Network softAPIP(){return *this;}
 String toString(){return "127.0.0.1";}
} WiFi;
unsigned esp_random(){return 123;}
#include "firmware/final/main.cpp"
extern "C" void DebugLog(const char *s){fputs(s,stderr);}
int main(){
 setup();
 assert(valid&&ai);
#ifdef HOME_STATION
 assert(WiFi.selectedMode==WIFI_AP_STA && WiFi.automatic);
 elapsed+=31000; serviceStation(); assert(WiFi.retries==1 && stationIP.empty());
 WiFi.state=WL_CONNECTED; elapsed+=1100; serviceStation(); assert(stationIP=="127.0.0.1");
 WiFi.state=0; elapsed+=1100; serviceStation(); assert(stationIP.empty());
#else
 assert(WiFi.selectedMode==WIFI_AP);
#endif
 int initialWrites=writes;
 assert(hostelProbe() && hostelProbe() && check() && writes==initialWrites);
 assert(!setClock("bad") && !setClock("1700000000"));
 Wire.connected=false;assert(!clockSec());Wire.connected=true;
 Wire.d[15]=128;assert(!clockSec());
 for(char c:std::string("SET 1798754400\n"))assert(clockCommand(c)==-1);
 assert(restarting && nowSec==1798754400+18000 && clockSec()==nowSec);
 restarting=false;
 assert(WiFi.password==wifiKey && !WiFi.password.empty());
 web.args={{"op","led"},{"id","2"},{"on","1"}};
 action();assert(web.code==401&&!manual[2]);
 web.auth="invalid-key-for-test";
 action();assert(web.code==401&&!manual[2]);
 verifyScenario();assert(web.code==401);
 web.auth=token;
 web.args["features"]="nan";verifyScenario();assert(web.code==400);
 web.args["features"]="0,1";verifyScenario();assert(web.code==400);
 const unsigned beforeEntries=entries;
 web.args["features"]="0,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0";
 verifyScenario();assert(web.code==200 && entries==beforeEntries && writes==initialWrites);
 web.args["features"]+=",1";verifyScenario();assert(web.code==400);
 action();assert(web.code==200 && manual[2]&&pins[33]&&logbook.h[2].n==1);
 action();assert(logbook.h[2].n==1);
 download(false);assert(web.reply.find("web_kettle_on")!=String::npos && web.reply.find("kettle_score")!=String::npos);
 web.args={{"op","departure"},{"minute","470"}};action();assert(web.code==200 && departureToday()==470);
 web.args["minute"]="490";action();assert(web.code==409 && departureToday()==470);
 web.args["op"]="off";action();assert(!manual[2]&&!pins[33]);
 web.args["op"]="check";action();assert(web.code==200);
 observeSensors();elapsed=200;observeSensors();web.args["op"]="d";action();assert(covered==0);
 web.args["op"]="b";action();assert(web.code==409);
 pins[34]=1;observeSensors();elapsed+=120;observeSensors();action();assert(logbook.polarity==1);
 for(int i=0;i<60;i++)recordEvent("test");
 download(false);assert(web.reply.find("uptime_s")==0);
 statusPage();assert(web.reply.find("\"flashTotal\":0")!=String::npos);
 serviceDashboard('F');assert(!mounted);
 serviceDashboard('F');assert(mounted);
 tick(nowSec+900);
 download(false);assert(web.reply.find("forecast")!=String::npos);
 statusPage();assert(web.code==200);
 puts(web.reply.c_str());
}
