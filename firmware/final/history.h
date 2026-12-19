#pragma once
#include <stdint.h>
#include <cmath>
// Times are local calendar seconds on a uniform 86400 s day.
struct History {
    int n;
    uint32_t e[160];  // alternating ON and OFF, oldest first
    bool on() const {return n%2;}
    bool append(uint32_t s){
        if(n && s<e[n-1])return false;
        if(n==160){
            if(s-e[1]<29*86400)return false;
            for(int i=2;i<n;i++)e[i-2]=e[i];
            n-=2;
        }
        e[n++]=s;
        return true;
    }
};
