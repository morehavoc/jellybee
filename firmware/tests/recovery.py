from pathlib import Path
import os, tempfile, subprocess
os.chdir(Path(__file__).resolve().parent.parent/'jellybee')
work = tempfile.TemporaryDirectory()
base = Path(work.name)
s=Path('motor.cpp').read_text()
h=Path('motor.h').read_text().split('#include <Arduino.h>')[1].split('#ifdef')[0]
(base/'motor_test.cpp').write_text('''
#include <cassert>
#include <algorithm>
#include <cstring>
#include <cstdint>
#include <cstdio>
using namespace std;
#define logf(...)
''' + h + '''
long stepPos, STEPS_PER_REV=1600, POCKETS=8, BUDGET_EXTRA_POCKETS=3, PRE_REVERSE_STEPS=133, PRE_PAUSE_MS=100,PARK_STEPS=40,JAM_MAX_TRIPS=6,JAM_LADDER_MAX=5;
constexpr bool SG_TRIP_ON=false;
int sampleCount,minSum,wSamples,wSum,wWindow[15],faultReading,mode,pulses,pending;
uint32_t beamBeans,t;
bool stopFlag,sgFault,watchJam,wentDry,uartOk=true;
constexpr int PIN_DIR=1,PIN_STEP=2,HIGH=1,LOW=0,DRY_POCKETS=4,SG_WINDOW=15,SG_TRIP_MEAN=64,LATE_BEAN_MS=400;
void beamDiscardEdges(){}
int beamNewBeans(){int b=pending;pending=0;beamBeans+=b;return b;}
bool beamClear(){return mode!=8;}
void motor(bool){}
void digitalWrite(int,int){}
void delayMicroseconds(int){}
unsigned micros(){return t;}
unsigned millis(){return t/1000;}
unsigned stepIntervalUs(){return 3750;}
struct Driver{int test_connection(){return mode==9;}int SG_RESULT(){return mode==6?50:mode==7?0:76;}}driver;
int waitStep(unsigned next,long& since){
 t=next;++pulses;assert(pulses<9000);
 if(mode==5&&pulses==937)stopFlag=true;
 if((mode==0&&pulses==200)||(mode==1&&pulses==1200)||(mode==2&&pulses==947)||(mode==4&&(pulses==160||(pulses>=1100&&pulses%150==50)))||(mode==10&&pulses==15)){
 since=0;beamBeans++;return 1;}
 return 0;
}
#define pdMS_TO_TICKS(x) (x)
void vTaskDelay(int ms){t+=ms*1000;if(mode==3&&!beamBeans&&pulses==933&&ms==400)pending=1;}
''' +s[s.index('static int turn('):s.index('#ifdef JB_BENCH')]+s[s.index('MoveResult motorDispense'):]+'''
int main(){
for(mode=0;mode<=11;mode++){
 pulses=t=beamBeans=pending=stepPos=0;stopFlag=mode==11;
 auto r=motorDispense(mode==4?10:1);
 printf("%d %d %d %d %d\\n",mode,pulses,r.counted,r.recoveries,r.dryRecoveries);
 if(mode<=4||mode==10)assert(r.counted==r.want);
 if(mode==1||mode==2||mode==4)assert(r.dryRecoveries==1);
 if(mode==2)assert(pulses==947);
 if(mode==3)assert(pulses==933&&!r.recoveries);
 if(mode==5||mode==11)assert(r.stopped);
 if(mode==6)assert(r.dry&&r.recoveries==5&&r.dryRecoveries==5);
 if(mode==7||mode==9)assert(r.driverFault&&!r.recoveries);
 if(mode==8)assert(!r.recoveries&&r.solid);
 if(mode==11)assert(!pulses);
}
mode=12;pulses=t=beamBeans=0;
auto r=motorDispense(1);assert(r.dry&&!r.solid&&r.recoveries==5&&r.dryRecoveries==5);
puts("13 passed");}
''')
subprocess.run(['c++','-std=c++17',str(base/'motor_test.cpp'),'-o',str(base/'test')],check=True)
subprocess.run([str(base/'test')],check=True)
