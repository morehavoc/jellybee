// Jellybee rev J. Stepped stereo tones for either MAX98357A channel.
#include <ESP_I2S.h>
I2SClass audio;
constexpr int rate=48000;
void setup(){
  pinMode(D3,OUTPUT); digitalWrite(D3,HIGH); // disable driver
  pinMode(D2,OUTPUT); digitalWrite(D2,LOW);
  Serial.begin(115200);
  audio.setPins(D8,D9,D10);
  if(!audio.begin(I2S_MODE_STD,rate,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO)){
    while(true){ Serial.println("I2S init failed"); delay(1000); }
  }
}
void loop(){
  // 10 ms blocks, continuous silence between chimes.
  static unsigned step=0;
  constexpr int levels[]={6400,9000,12800};
  const int peak=levels[step];
  static int16_t pcm[960];
  const int hz[]={523,659,784};
  for(int b=0;b<500;b++){
    int note=b/25;
    for(int i=0;i<480;i++){
      int n=(b%25)*480+i;
      float env=min(1.f,min(n/480.f,(9599-n)/2400.f));
      int16_t v=(note<3 && n<9600) ? peak*env*sinf(2*PI*hz[note]*n/rate) : 0;
      pcm[2*i]=pcm[2*i+1]=v;
    }
    if(audio.write((uint8_t*)pcm,sizeof pcm)!=sizeof pcm) Serial.println("short audio write");
  }
  step=(step+1)%3;
}
