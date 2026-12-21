#include "beam.h"
#include "config.h"
#include "util.h"

volatile uint32_t beamBeans = 0, beamLongBeans = 0, beamShortPulses = 0, beamLostEdges = 0;

static volatile uint32_t edgeT[32];
static volatile uint8_t  edgeLv[32];
static volatile uint8_t  edgeHead = 0, edgeTail = 0;
static int      idleLevel = HIGH;
static bool     inBean = false;
static uint32_t beanStart = 0;
static uint32_t beanDurSum = 0, beanDurN = 0;

static void IRAM_ATTR beamISR() {
  uint8_t h = edgeHead;
  if (uint8_t(h - edgeTail) >= 32) { beamLostEdges = beamLostEdges + 1; return; }
  edgeT[h & 31] = micros();
  edgeLv[h & 31] = digitalRead(PIN_BEAM);
  edgeHead = h + 1;
}

void beamBegin() {
  pinMode(PIN_BEAM, INPUT_PULLUP);
  int hi = 0;
  for (int i = 0; i < 50; i++) { hi += digitalRead(PIN_BEAM); delay(4); }
  idleLevel = hi > 25 ? HIGH : LOW;    // the modules differ in polarity, so learn "clear" instead of assuming it
  attachInterrupt(digitalPinToInterrupt(PIN_BEAM), beamISR, CHANGE);
}

int beamIdleLevel() { return idleLevel; }

bool beamClear() { return digitalRead(PIN_BEAM) == idleLevel && !inBean; }

void beamDiscardEdges() { edgeTail = edgeHead; inBean = false; }

int beamNewBeans() {
  int n = 0;
  while (edgeTail != edgeHead) {
    uint32_t t = edgeT[edgeTail & 31]; int lv = edgeLv[edgeTail & 31]; edgeTail = edgeTail + 1;
    if (!inBean && lv != idleLevel) { inBean = true; beanStart = t; }
    else if (inBean && lv == idleLevel) {
      uint32_t dur = t - beanStart; inBean = false;
      if (dur >= MIN_BEAN_US) {
        float avg = beanDurN ? (float)beanDurSum / beanDurN : 0;
        bool isLong = beanDurN >= 5 && dur > 1.7f * avg;   // much longer than usual: probably two beans touching
        beamBeans = beamBeans + 1; n++;
        if (isLong) beamLongBeans = beamLongBeans + 1; else { beanDurSum += dur; beanDurN++; }
        logf("  bean %lu (%lu ms in the beam%s)\n", (unsigned long)beamBeans, (unsigned long)(dur / 1000),
             isLong ? ", LONG: maybe two" : "");
      } else {
        beamShortPulses = beamShortPulses + 1;
        logf("  short pulse %lu us, not counted\n", (unsigned long)dur);
      }
    }
  }
  return n;
}
