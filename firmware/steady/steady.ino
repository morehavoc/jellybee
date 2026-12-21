// Jellybee steady-tone diagnostic. Precompute before starting I2S.
#include <ESP_I2S.h>
I2SClass audio;
constexpr int frames=4800;
static int16_t blocks[4][frames*2]; // attack, sustain, release, silence
void setup(){
  for(int i=0;i<frames;i++){
    int16_t v=lround(6400*sin(2*PI*66*i/frames));
    for(int c=0;c<2;c++){
      blocks[0][2*i+c]=v*i/(frames-1);
      blocks[1][2*i+c]=v;
      blocks[2][2*i+c]=v*(frames-1-i)/(frames-1);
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
  for(int b=0;b<40;b++){
    int k=b==0?0:b<19?1:b==19?2:3;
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
