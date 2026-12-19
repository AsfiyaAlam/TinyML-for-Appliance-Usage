#include <cstdio>
#include "../dashboard/hostel_probe.h"
extern "C" void DebugLog(const char *s){fputs(s,stderr);}
int main(){
    if(!check())return 1;
    printf("Hostel model PASS, 6 reference cases, arena %zu bytes\n",engine->arena_used_bytes());
}
