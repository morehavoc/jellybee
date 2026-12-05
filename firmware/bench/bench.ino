// Jellybee bench-test firmware (v0.1): turn the metering disc from the motor and count beans through the break-beam.
// Board: Seeed XIAO ESP32-C6 (arduino-esp32 core 3.x, FQBN esp32:esp32:XIAO_ESP32C6). Serial console at 115200 over USB.
// No WiFi, no LEDs, no sound: this is only for testing the mechanism. Wiring: Loose/notes/jellybee-wiring.md.
//
// Commands (type one and press Enter):
//   d N      dispense N beans: turn until N have been counted, then park between two pockets
//   run N    turn N pockets and print how many beans each pocket gave (the same test as the simulation)
//   p        advance one pocket          r      one full turn (check it really is one turn)
//   s X      speed in degrees per second (default 60)        dir    flip the turning direction
//   spr N    steps per turn (default 1600 = 200-step motor x 8 microsteps)
//   park N   extra steps after the last bean before stopping (default 40)
//   j        un-jam: back 20 degrees, forward 20 degrees      beam   show the beam for 5 s
//   stop     stop now                    cfg    show the settings      zero   clear the totals

#include <Arduino.h>

const int PIN_BEAM = D1;   // break-beam receiver output
const int PIN_EN   = D3;   // TMC2209 EN (LOW = motor on)
const int PIN_STEP = D4;
const int PIN_DIR  = D5;

const int POCKETS = 8;
long   stepsPerRev = 1600;
float  degPerSec   = 60.0;
bool   dirFlip     = false;
long   parkSteps   = 40;
const unsigned long MIN_BEAN_US  = 1500;      // shorter blips are noise
const unsigned long NO_BEAN_MS   = 12000;     // "empty or jammed" if nothing falls for this long while turning

// ---- beam: the interrupt only records edges; the main loop turns them into beans ----
volatile unsigned long edgeT[32];
volatile uint8_t edgeLv[32];
volatile uint8_t edgeHead = 0;
uint8_t edgeTail = 0;
int idleLevel = HIGH;                // level when nothing is in the beam, measured at start-up
bool inBean = false;
unsigned long beanStart = 0;
unsigned long beans = 0, longBeans = 0;
unsigned long beanDurSum = 0, beanDurN = 0;
long lastBeanStep = 0;

void IRAM_ATTR beamISR() {
  uint8_t h = edgeHead;
  edgeT[h & 31] = micros();
  edgeLv[h & 31] = digitalRead(PIN_BEAM);
  edgeHead = h + 1;
}

// ---- stepper ----
long stepPos = 0;                    // total steps taken forward
bool motorOn = false;
unsigned long stepIntervalUs() { return (unsigned long)(1000000.0 / (degPerSec / 360.0 * stepsPerRev)); }
void motor(bool on) { digitalWrite(PIN_EN, on ? LOW : HIGH); motorOn = on; if (on) delay(5); }

bool stopFlag = false;
void pollStop() {                    // any key during a move stops it
  if (Serial.available()) { while (Serial.available()) Serial.read(); stopFlag = true; }
}

int newBeans() {                     // process recorded edges; returns how many beans finished since the last call
  int n = 0;
  while (edgeTail != edgeHead) {
    unsigned long t = edgeT[edgeTail & 31]; int lv = edgeLv[edgeTail & 31]; edgeTail++;
    if (!inBean && lv != idleLevel) { inBean = true; beanStart = t; }
    else if (inBean && lv == idleLevel) {
      unsigned long dur = t - beanStart; inBean = false;
      if (dur >= MIN_BEAN_US) {
        float avg = beanDurN ? (float)beanDurSum / beanDurN : 0;
        bool isLong = beanDurN >= 5 && dur > 1.7 * avg;      // much longer than usual: probably two beans touching
        beans++; n++; lastBeanStep = stepPos;
        if (isLong) longBeans++; else { beanDurSum += dur; beanDurN++; }
        Serial.printf("  bean %lu  (%lu ms in the beam%s)\n", beans, dur / 1000, isLong ? ", LONG: maybe two" : "");
      }
    }
  }
  return n;
}

// turn `steps` forward (or back if negative) with a short ramp. Returns beans counted on the way.
// If stopAfterBeans > 0, stops early once that many have been counted.
int turn(long steps, int stopAfterBeans = 0) {
  bool fwd = steps >= 0; long n = labs(steps);
  digitalWrite(PIN_DIR, (fwd ^ dirFlip) ? HIGH : LOW);
  motor(true);
  unsigned long cruise = stepIntervalUs(), iv = cruise * 4, lastBean = millis();
  int got = 0;
  for (long i = 0; i < n && !stopFlag; i++) {
    digitalWrite(PIN_STEP, HIGH); delayMicroseconds(4); digitalWrite(PIN_STEP, LOW);
    stepPos += fwd ? 1 : -1;
    if (iv > cruise) iv -= (iv - cruise) / 12 + 1;           // ramp up
    unsigned long t0 = micros();
    while (micros() - t0 < iv) { int b = newBeans(); if (b) { got += b; lastBean = millis(); } }
    if ((i & 63) == 0) pollStop();
    if (stopAfterBeans && got >= stopAfterBeans) break;
    if (stopAfterBeans && millis() - lastBean > NO_BEAN_MS) { Serial.println("  no bean for 12 s: empty or jammed"); break; }
  }
  return got;
}

void finish() { delay(400); newBeans(); motor(false); stopFlag = false; }   // let a falling bean pass the beam, then motor off

void dispense(int want) {
  Serial.printf("dispensing %d\n", want);
  unsigned long before = beans;
  turn(stepsPerRev * 50L, want);                 // up to 50 turns; stops at the count, a jam, or a key press
  turn(parkSteps);                               // park with the exit between two pockets
  finish();
  long got = beans - before;
  Serial.printf("asked %d, counted %ld%s\n", want, got, got == want ? "" : got > want ? "  (over: a double on the last pocket)" : "  (short)");
}

void runPockets(int n) {
  Serial.printf("running %d pockets at %.0f deg/s\n", n, degPerSec);
  int hist[4] = {0, 0, 0, 0}; long total = 0;
  long per = stepsPerRev / POCKETS;
  for (int k = 0; k < n && !stopFlag; k++) {
    int b = turn(per);
    hist[b > 3 ? 3 : b]++; total += b;
    Serial.printf("pocket %d: %d\n", k + 1, b);
  }
  finish();
  Serial.printf("pockets %d: none %d, one %d, two %d, three+ %d; beans %ld; long pulses so far %lu\n", n, hist[0], hist[1], hist[2], hist[3], total, longBeans);
}

void showCfg() {
  Serial.printf("speed %.0f deg/s, %ld steps/turn, park %ld steps, direction %s, beam idle level %s, totals: %lu beans (%lu long)\n",
                degPerSec, stepsPerRev, parkSteps, dirFlip ? "flipped" : "normal", idleLevel ? "HIGH" : "LOW", beans, longBeans);
}

void setup() {
  pinMode(PIN_EN, OUTPUT); digitalWrite(PIN_EN, HIGH);       // motor off
  pinMode(PIN_STEP, OUTPUT); pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_BEAM, INPUT_PULLUP);
  Serial.begin(115200);
  delay(1500);
  int hi = 0; for (int i = 0; i < 50; i++) { hi += digitalRead(PIN_BEAM); delay(4); }
  idleLevel = hi > 25 ? HIGH : LOW;                          // the beam must be clear at power-up
  attachInterrupt(digitalPinToInterrupt(PIN_BEAM), beamISR, CHANGE);
  Serial.println("\nJellybee bench test. Type cfg, r, p, d 5, run 16 ...");
  showCfg();
}

void loop() {
  newBeans();
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n'); line.trim();
  if (!line.length()) return;
  int sp = line.indexOf(' ');
  String cmd = sp < 0 ? line : line.substring(0, sp);
  float arg = sp < 0 ? 0 : line.substring(sp + 1).toFloat();
  stopFlag = false;
  if (cmd == "d") dispense(max(1, (int)arg));
  else if (cmd == "run") runPockets(max(1, (int)arg));
  else if (cmd == "p") { int b = turn(stepsPerRev / POCKETS); finish(); Serial.printf("one pocket: %d bean(s)\n", b); }
  else if (cmd == "r") { int b = turn(stepsPerRev); finish(); Serial.printf("one turn: %d bean(s)\n", b); }
  else if (cmd == "s") { if (arg >= 5 && arg <= 720) degPerSec = arg; showCfg(); }
  else if (cmd == "spr") { if (arg >= 200) stepsPerRev = (long)arg; showCfg(); }
  else if (cmd == "park") { parkSteps = (long)arg; showCfg(); }
  else if (cmd == "dir") { dirFlip = !dirFlip; showCfg(); }
  else if (cmd == "j") { turn(-stepsPerRev / 18); turn(stepsPerRev / 18); finish(); Serial.println("un-jam done"); }
  else if (cmd == "beam") { unsigned long t = millis(); int last = -1; while (millis() - t < 5000) { int v = digitalRead(PIN_BEAM); if (v != last) { Serial.println(v == idleLevel ? "clear" : "BLOCKED"); last = v; } } edgeTail = edgeHead; inBean = false; }
  else if (cmd == "zero") { beans = longBeans = 0; beanDurSum = beanDurN = 0; showCfg(); }
  else if (cmd == "cfg") showCfg();
  else if (cmd == "stop") { motor(false); Serial.println("stopped"); }
  else Serial.println("commands: d N | run N | p | r | s X | spr N | park N | dir | j | beam | zero | cfg | stop");
}
