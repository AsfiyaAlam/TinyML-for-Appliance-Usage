struct Clock {
 int k=0;
 bool address=true,connected=true;
 uint8_t d[16]={0,0,0,5,1,1,0x27};
 bool begin(int,int){return true;}
 void setTimeOut(int){}
 void beginTransmission(int){address=true;}
 void write(uint8_t b){
    if(address){k=b;address=false;}
    else if(connected && k<16)d[k++]=b;
 }
 void write(const uint8_t *p,size_t n){while(n--)write(*p++);}
 int endTransmission(bool=true){return connected?0:2;}
 int requestFrom(int,int count){return connected?count:0;}
 uint8_t read(){return d[k++];}
} Wire;
