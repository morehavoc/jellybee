// Rev J. Render the original chime before starting I2S.
#include <ESP_I2S.h>
I2SClass audio;
constexpr int frames=4800;
static int16_t blocks[8][frames*2]; // seven audio blocks, one silent
void setup(){
  constexpr int hz[]={523,659,784};
  for(int note=0;note<3;note++){
    for(int n=0;n<9600;n++){
      int i=note*12000+n;
      float env=min(1.f,min(n/480.f,(9599-n)/2400.f));
      int16_t v=lround(6400*env*sin(2*PI*hz[note]*n/48000));
      auto &block=blocks[i/frames];
      block[2*(i%frames)]=block[2*(i%frames)+1]=v;
    }
  }
  pinMode(D3,OUTPUT); digitalWrite(D3,HIGH); // disable driver
  pinMode(D2,OUTPUT); digitalWrite(D2,LOW);
  Serial.begin(115200);
  audio.setPins(D8,D9,D10);
  if(!audio.begin(I2S_MODE_STD,48000,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO)){
    while(true){ Serial.println("I2S init failed"); delay(1000); }
  }
}
void loop(){
  for(int b=0;b<50;b++){
    int k=min(b,7);
    const uint8_t* p=(const uint8_t*)blocks[k];
    size_t left=sizeof blocks[k];
    while(left){
      size_t sent=audio.write(p,left);
      if(!sent){delay(1); continue;}
      p+=sent;
      left-=sent;
    }
  }
}
