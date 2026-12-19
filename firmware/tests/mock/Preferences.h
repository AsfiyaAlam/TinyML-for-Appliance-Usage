#include <vector>
#include <cstring>
#include <map>
#include <string>
struct Preferences {
 std::map<std::string,std::vector<uint8_t>> records;
 bool begin(const char*,bool){return true;}
 bool isKey(const char* name){return records.count(name)!=0;}
 size_t putBytes(const char *name,const void *p,size_t n){auto &bytes=records[name];bytes.resize(n);memcpy(bytes.data(),p,n);return n;}
 size_t getBytes(const char *name,void *p,size_t n){auto &bytes=records[name];if(n!=bytes.size())return 0;memcpy(p,bytes.data(),n);return n;}
};
