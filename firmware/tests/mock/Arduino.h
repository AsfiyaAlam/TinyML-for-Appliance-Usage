#pragma once
#include <cstdio>
#include <cstdint>
#include <cstdlib>
constexpr int LOW=0,HIGH=1,INPUT=2,OUTPUT=3,INPUT_PULLUP=4;
int pins[40],writes;
uint32_t elapsed=0;
uint32_t micros(){return 1000*elapsed;}
uint32_t millis(){return elapsed;}
void delay(int i){elapsed+=i;}
void pinMode(int p,int mode){if(mode==INPUT_PULLUP)pins[p]=HIGH;}
int digitalRead(int p){return pins[p];}
void digitalWrite(int p,int level){writes++;pins[p]=level;}
struct Console{
 void begin(int){}
 void println(const char*){}
 template<typename... T> void printf(const char*,T...){}
 int available(){return 0;}
 int read(){return 0;}
} Serial;
struct Device{
 unsigned getFreeHeap(){return 0;}
 unsigned getMinFreeHeap(){return 0;}
} ESP;
