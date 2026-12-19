// Temporary XIAO ESP32-C6 test. D2 through AHCT125 to front DIN.
// Keep motor supply disconnected. 15 front pixels and 16 dark rim pixels.
#include "esp32-hal-rmt.h"
rmt_data_t frame[31*24];
void show(int selected, uint8_t r, uint8_t g, uint8_t b, int ms) {
  for(int i=0;i<31;i++){
    uint32_t grb = i<15 && (selected<0 || selected==i) ? (g<<16)|(r<<8)|b : 0;
    for(int j=0;j<24;j++){
      auto &s=frame[i*24+j];
      s.level0=1; s.level1=0;
      s.duration0=(grb & (1UL<<(23-j))) ? 16 : 7;
      s.duration1=25-s.duration0;
    }
  }
  if(!rmtWrite(D2,frame,31*24,100)) Serial.println("LED write failed");
  delay(ms);
}
void setup(){
  pinMode(D3,OUTPUT); digitalWrite(D3,HIGH);
  Serial.begin(115200);
  if(!rmtInit(D2,RMT_TX_MODE,RMT_MEM_NUM_BLOCKS_1,20000000)){
    while(true){Serial.println("RMT init failed");delay(1000);}
  }
  show(-1,0,0,0,1000);
}
void loop(){
  for(int i=0;i<15;i++) show(i,96,96,96,350);
  for(int level=12;level<=96;level*=2) show(-1,level,level,level,3000);
  show(-1,112,44,0,4000);
  show(-1,0,0,0,2000);
}
