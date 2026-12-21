// Jellybee first-spin test (bench v0.12 + autorun). Runs once at each power-up on main power, no USB needed:
// waits 10 s, sets the driver to 1000 mA over UART (no UART answer = motor never switches on), turns one pocket,
// waits 3 s, turns one full turn, then switches the motor off and stays off. The serial console still works.
// Based on: Jellybee bench-test firmware (v0.12): turn the metering disc from the motor and count beans through the break-beam.
// Board: Seeed XIAO ESP32-C6 (arduino-esp32 core 3.x, FQBN esp32:esp32:XIAO_ESP32C6). Serial console at 115200 over USB.
// No WiFi, no LEDs, no sound: this is only for testing the mechanism. Wiring: Loose/notes/jellybee-wiring.md.
//
// Commands (type one and press Enter):
//   d N      dispense N beans: turn until N have been counted, then park between two pockets
//   run N    turn N pockets and print how many beans each pocket gave (the same test as the simulation)
//   p        advance one pocket          r      one full turn (check it really is one turn)      t N   turn N degrees
//   s X      speed in degrees per second (default 60)        dir    flip the turning direction
//   spr N    steps per turn (default 1600 = 200-step motor x 8 microsteps)
//   park N   extra steps after the last bean before stopping (default 40)
//   j        un-jam: back 20 degrees, forward 20 degrees      beam   show the beam for 5 s
//   stop     stop now                    cfg    show the settings      zero   clear the totals
//   dry N    stop after N dry pockets (default 6). trace logs raw pulses for 30 seconds.
// Optional, only if the driver's UART is wired (D6 through 1 k and D7 direct, both to PDN/UART):
//   uart     connect to the driver       cur N  motor current in mA RMS (e.g. cur 1000)
//   sg       one turn, printing the driver's load reading (StallGuard) so we can see if a stall shows up

#include <Arduino.h>
#include <TMCStepper.h>

const int PIN_BEAM = D1;   // break-beam receiver output
const int PIN_EN   = D3;   // TMC2209 EN (LOW = motor on)
const int PIN_STEP = D4;
const int PIN_DIR  = D5;

const int PIN_UART_TX = D6;   // optional: through 1 k to the driver's PDN/UART
const int PIN_UART_RX = D7;   // optional: straight to the driver's PDN/UART
TMC2209Stepper driver(&Serial1, 0.11f, 0);   // BigTreeTech V1.3: 0.11 ohm sense resistors, address 0 (MS1/MS2 unconnected)
bool uartOk = false;

const int POCKETS = 8;
int  dryPockets = 6;                 // this many pockets with no bean = assume a jam (the 2-3 pockets under the guard start empty)
bool wentDry = false;
long   stepsPerRev = 1600;
float  degPerSec   = 60.0;
bool   dirFlip     = false;
long   parkSteps   = 40;
const unsigned long MIN_BEAN_US  = 1000;      // shorter blips are noise; 1014 us was a real grazing bean (2026-12-12)

// ---- beam: the interrupt only records edges; the main loop turns them into beans ----
volatile unsigned long edgeT[32];
volatile uint8_t edgeLv[32];
volatile uint8_t edgeHead = 0;
volatile uint8_t edgeTail = 0;
volatile unsigned long lostEdges = 0;
struct Pulse { unsigned long start, width; };
Pulse pulses[512];
int pulseCount = 0;
bool recording = false;
int idleLevel = HIGH;                // level when nothing is in the beam, measured at start-up
bool inBean = false;
unsigned long beanStart = 0;
unsigned long beans = 0, longBeans = 0, shortPulses = 0;
unsigned long beanDurSum = 0, beanDurN = 0;
long lastBeanStep = 0;

void IRAM_ATTR beamISR() {
  uint8_t h = edgeHead;
  if (uint8_t(h-edgeTail) >= 32) { lostEdges++; return; }
  edgeT[h & 31] = micros();
  edgeLv[h & 31] = digitalRead(PIN_BEAM);
  edgeHead = h + 1;
}

// ---- stepper ----
long stepPos = 0;                    // total steps taken forward
bool motorOn = false;
unsigned long stepIntervalUs() { return (unsigned long)(1000000.0 / (degPerSec / 360.0 * stepsPerRev)); }
// The driver tunes its quiet mode while standing still with current on, so give it 300 ms after switching on
// before the first step (v0.2 waited 5 ms and the first real move rattled).
void motor(bool on) { if (on && !motorOn) { digitalWrite(PIN_EN, LOW); delay(300); } if (!on) digitalWrite(PIN_EN, HIGH); motorOn = on; }

bool stopFlag = false;
void pollStop() {                    // any key during a move stops it
  if (Serial.available()) { while (Serial.available()) Serial.read(); stopFlag = true; }
}

// StallGuard watch during a move (only when the driver UART is talking)
bool watchJam = false;
int wWindow[15], wSamples = 0, wSum = 0;
unsigned long lastSg = 0;

int newBeans() {                     // process recorded edges; returns how many beans finished since the last call
  int n = 0;
  while (edgeTail != edgeHead) {
    unsigned long t = edgeT[edgeTail & 31]; int lv = edgeLv[edgeTail & 31]; edgeTail++;
    if (!inBean && lv != idleLevel) { inBean = true; beanStart = t; }
    else if (inBean && lv == idleLevel) {
      unsigned long dur = t - beanStart; inBean = false;
      if (recording) {
        if (pulseCount < 512) pulses[pulseCount] = {beanStart, dur};
        pulseCount++;
      }
      if (dur >= MIN_BEAN_US) {
        float avg = beanDurN ? (float)beanDurSum / beanDurN : 0;
        bool isLong = beanDurN >= 5 && dur > 1.7 * avg;      // much longer than usual: probably two beans touching
        beans++; n++; lastBeanStep = stepPos;
        if (isLong) longBeans++; else { beanDurSum += dur; beanDurN++; }
        Serial.printf("  bean %lu  (%lu ms in the beam%s)\n", beans, dur / 1000, isLong ? ", LONG: maybe two" : "");
      } else { shortPulses++; Serial.printf("  short pulse %lu us, not counted\n", dur); }
    }
  }
  return n;
}

// turn `steps` forward (or back if negative) with a short ramp. Returns beans counted on the way.
// If stopAfterBeans > 0, stops early once that many have been counted.
// If watch and uartOk, a forward move also samples StallGuard and stops with watchJam set when the rolling mean trips.
int turn(long steps, int stopAfterBeans = 0, bool watch = false) {
  bool fwd = steps >= 0; long n = labs(steps);
  digitalWrite(PIN_DIR, (fwd ^ dirFlip) ? HIGH : LOW);
  motor(true);
  unsigned long cruise = stepIntervalUs(), iv = cruise * 4;
  long sinceBean = 0, dryLimit = (long)dryPockets * stepsPerRev / POCKETS;
  int got = 0; wentDry = false;
  unsigned long tNext = micros(), lastPoll = millis();
  bool watching = watch && uartOk && fwd && degPerSec == 60;  // the 64 sum threshold is tuned for 60 deg/s
  for (long i = 0; i < n && !stopFlag; i++) {
    digitalWrite(PIN_STEP, HIGH); delayMicroseconds(4); digitalWrite(PIN_STEP, LOW);
    stepPos += fwd ? 1 : -1;
    if (iv > cruise) iv -= (iv - cruise) / 12 + 1;           // ramp up
    tNext += iv;                                             // steps are scheduled on a fixed clock, so one slow loop cannot bunch them
    sinceBean++;
    while ((long)(tNext - micros()) > 0) { int b = newBeans(); if (b) { got += b; sinceBean = 0; } }
    if (watching && millis() - lastSg >= 100) {
      lastSg = millis();
      unsigned v = driver.SG_RESULT();
      if (!v || v > 1023) { Serial.println("invalid load or stall"); motor(false); stopFlag = true; break; }
      int slot = wSamples++ % 15;
      wSum -= wWindow[slot]; wWindow[slot] = v; wSum += v;
      if (wSamples >= 15 && wSum < 60*15) {
        Serial.printf("watch jam at %ld (sum %d)\n", stepPos, wSum);
        motor(false); watchJam = true; break;
      }
    }
    if (millis() - lastPoll > 150) { lastPoll = millis(); pollStop(); }
    if (stopAfterBeans && got >= stopAfterBeans) break;
    if (stopAfterBeans && fwd && sinceBean >= dryLimit) { wentDry = true; break; }
  }
  return got;
}

// Escalating anti-jam, his ladder: 1 = short reverse, 2 = shimmy, 3 = back up 90 deg and return.
// Returns beans counted during the recovery: a bean that falls while backing up is delivered, so it counts.
int recoverJam(int level) {
  int got = 0;
  if (level <= 1) {
    Serial.println("anti-jam 1: 20 deg reverse");
    got += turn(-stepsPerRev/18);
  } else if (level == 2) {
    Serial.println("anti-jam 2: shimmy");
    for (int c = 0; c < 3; c++) {
      got += turn(-stepsPerRev/72); motor(false); delay(300); pollStop();
      if (stopFlag || driver.test_connection()) return got;
      got += turn(+stepsPerRev/72); motor(false); delay(300); pollStop();
      if (stopFlag || driver.test_connection()) return got;
    }
  } else {
    Serial.println("anti-jam 3: 90 deg back and return");
    got += turn(-stepsPerRev/4); motor(false); delay(500); pollStop();
    if (stopFlag || driver.test_connection()) return got;
    got += turn(+stepsPerRev/4);
  }
  motor(false); delay(300); pollStop();
  return got;
}

int finish() { delay(400); int late = newBeans(); motor(false); stopFlag = false; return late; }   // let a falling bean pass the beam, then motor off

// Dispense with escalating anti-jam (needs the driver UART; without it, plain turn, no recovery).
// Ladder is per dispense: each request starts at level 1. Within one request it resets to 1 after
// a full clean rotation. Stops as "jammed solid" after the ladder's third level fails (or 6 trips
// spread out). Beans that fall during recovery moves count toward the request too (v0.11).
void dispense(int want) {
  if (want < 1 || want > 40 || digitalRead(PIN_BEAM) != idleLevel || inBean) {
    Serial.println("Need clear beam and 1..40 beans"); return;
  }
  if (!uartOk) Serial.println("note: no driver UART, dispensing WITHOUT stall watching or recovery");
  unsigned long before = beans;
  long pitch = stepsPerRev / POCKETS;
  long budget = (want + 3L) * pitch;
  long start = stepPos;
  int seen = 0, level = 0, trips = 0;
  long clean = 0;
  bool solid = false;
  while (seen < want && !stopFlag) {
    long remaining = budget - (stepPos - start);
    if (remaining <= 0) break;
    watchJam = false; wSamples = wSum = 0;
    memset(wWindow, 0, sizeof wWindow);
    long posBefore = stepPos;
    seen += turn(remaining, want - seen, true);
    if (!watchJam) {
      clean += stepPos - posBefore;
      if (level && clean >= stepsPerRev) { level = 0; Serial.println("clean turn: anti-jam ladder reset"); }
      break;                            // reached the count, went dry, or stopped
    }
    clean = 0;
    trips++;
    if (trips >= 6 || level >= 3) { solid = true; break; }
    level++;
    Serial.printf("jam after %ld steps, trying level %d\n", stepPos - start, level);
    seen += recoverJam(level);              // a bean knocked loose while clearing counts toward the request
    if (level == 3) budget += stepsPerRev/4;   // the 90 deg return forward spends budget
    if (stopFlag) break;
  }
  long remaining = budget - (stepPos - start);
  if (seen >= want && !stopFlag && !solid && parkSteps > 0)
    turn(min(remaining, parkSteps));
  bool uncertain = stopFlag || solid || seen < want;
  finish();
  Serial.printf("asked %d, detected %lu, steps %ld/%ld shorts %lu lostEdges %lu%s%s\n", want, beans-before,
                stepPos-start, budget, shortPulses, lostEdges, solid ? " JAMMED SOLID: needs a hand" : "",
                (!solid && uncertain) ? " DELIVERY UNKNOWN" : "");
}

void traceBeam() {
  motor(false);
  edgeTail = edgeHead;
  inBean = false;
  unsigned long start = millis(), pulse = 0;
  bool blocked = digitalRead(PIN_BEAM) != idleLevel;
  int raw = 0, accepted = 0;
  Serial.printf("trace 30s, idle=%d, now=%d\n", idleLevel, digitalRead(PIN_BEAM));
  while (millis()-start < 30000 && !stopFlag) {
    pollStop();
    while (edgeTail != edgeHead) {
      int i = edgeTail++ & 31;
      unsigned long t = edgeT[i];
      bool next = edgeLv[i] != idleLevel;
      if (next && !blocked) pulse = t;
      if (!next && blocked && pulse) {
        unsigned long width = t-pulse;
        raw++;
        if (width >= MIN_BEAN_US) accepted++;
        Serial.printf("pulse %d: %lu us %s\n", raw, width, width >= MIN_BEAN_US ? "pass" : "short");
      }
      blocked = next;
    }
    delay(1);
  }
  Serial.printf("raw %d, passed %d, end %s\n", raw, accepted, blocked ? "BLOCKED" : "clear");
}

// ---- optional driver UART: set the current, read the load (StallGuard) ----
void uartConnect() {
  Serial1.begin(115200, SERIAL_8N1, PIN_UART_RX, PIN_UART_TX);
  delay(50);
  driver.begin();
  uint8_t r = driver.test_connection();          // 0 = ok
  uartOk = (r == 0);
  if (!uartOk) { Serial.printf("driver UART: no answer (code %u). Check D6 -> 1 k -> PDN/UART and D7 -> PDN/UART, and that the driver has motor power.\n", r); return; }
  driver.toff(4); driver.microsteps(8); driver.pwm_autoscale(true); driver.en_spreadCycle(false);   // quiet mode: StallGuard only works in it
  driver.rms_current(1000); driver.TCOOLTHRS(0xFFFFF); driver.SGTHRS(0);
  stepsPerRev = 1600;
  Serial.println("driver UART ok: quiet mode, 8 microsteps, 1000 mA. The current screw is now ignored.");
}

// Fixed travel bench test. Never add forward steps to replace lost motion.
void continuousTest() {
  if (!uartOk || degPerSec != 60 || stepsPerRev != 1600 || dirFlip ||
      idleLevel != HIGH || digitalRead(PIN_BEAM) != HIGH || driver.test_connection()) {
    Serial.println("sg5 refused: check UART, clear beam and default motion settings");
    return;
  }
  unsigned long origin = micros(), lostBefore = lostEdges;
  pulseCount = 0;
  recording = true;
  unsigned long before = beans, iv = stepIntervalUs();
  int window[15] = {}, samples = 0, sum = 0;
  int jamLevel = 0, trips = 0;
  long forward = 0, cleanSinceJam = 0;
  digitalWrite(PIN_DIR, HIGH);
  motor(true);
  unsigned long last = millis();
  while (forward < 8000 && !stopFlag) {
    pollStop();
    if (stopFlag) break;
    digitalWrite(PIN_STEP, HIGH); delayMicroseconds(4); digitalWrite(PIN_STEP, LOW);
    forward++; stepPos++;
    if (jamLevel && ++cleanSinceJam >= stepsPerRev) {   // a full clean turn resets the ladder
      jamLevel = 0;
      Serial.printf("clean turn at %ld: anti-jam ladder reset\n", forward);
    }
    unsigned long start = micros();
    while (micros()-start < iv) newBeans();
    if (millis()-last < 100) continue;
    last = millis();
    unsigned v = driver.SG_RESULT();
    Serial.printf("sg %ld %u\n", forward, v);
    if (!v || v > 1023) { Serial.println("invalid load or stall"); break; }
    int slot = samples++ % 15;
    sum -= window[slot];
    window[slot] = v;
    sum += v;
    if (samples < 15 || sum >= 60*15) continue;
    motor(false);
    Serial.printf("suspected jam at %ld, sum %d, level %d\n", forward, sum, jamLevel+1);
    trips++;
    if (trips >= 8) { Serial.println("too many jams in one run: stopping"); break; }
    if (jamLevel >= 3 || forward == 8000) break;
    delay(300); pollStop();
    if (stopFlag || driver.test_connection()) break;
    jamLevel++;
    cleanSinceJam = 0;
    recoverJam(jamLevel);
    delay(300); pollStop();
    if (stopFlag || driver.test_connection()) break;
    memset(window, 0, sizeof window);
    samples = sum = 0;
    digitalWrite(PIN_DIR, HIGH);
    motor(true);
    last = millis();
  }
  motor(false);
  finish();
  recording = false;
  for (int i=0; i<pulseCount && i<512; i++)
    Serial.printf("raw %lu %lu\n", pulses[i].start-origin, pulses[i].width);
  Serial.printf("pulses %d lostEdges %lu pending %d\n", pulseCount, lostEdges-lostBefore, inBean);
  Serial.printf("sg5 stopped forward=%ld jamlevel=%d trips=%d detected=%lu\n",forward,jamLevel,trips,beans-before);
  if (jamLevel >= 3 || trips >= 8) Serial.println("jammed solid: needs a hand");
}

void sgTurn() {
  if (!uartOk) { Serial.println("type uart first"); return; }
  Serial.printf("one turn at %.0f deg/s; load reading every 0.1 s (lower = more load). Keep hands clear.\n", degPerSec);
  digitalWrite(PIN_DIR, dirFlip ? LOW : HIGH); motor(true);
  unsigned long iv = stepIntervalUs(), lastPrint = millis(); uint32_t mn = 1023, mx = 0;
  for (long i = 0; i < stepsPerRev && !stopFlag; i++) {
    digitalWrite(PIN_STEP, HIGH); delayMicroseconds(4); digitalWrite(PIN_STEP, LOW); stepPos++;
    unsigned long t0 = micros(); while (micros() - t0 < iv) newBeans();
    if (millis() - lastPrint >= 100) { lastPrint = millis(); uint16_t v = driver.SG_RESULT(); mn = min<uint32_t>(mn, v); mx = max<uint32_t>(mx, v); Serial.printf("  %u\n", v); pollStop(); }
  }
  finish();
  Serial.printf("load reading: lowest %lu, highest %lu\n", (unsigned long)mn, (unsigned long)mx);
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
  int late = finish();
  total += late;
  Serial.printf("late (outside histogram): %d\n", late);
  Serial.printf("pockets %d: none %d, one %d, two %d, three+ %d; beans %ld; long pulses so far %lu\n", n, hist[0], hist[1], hist[2], hist[3], total, longBeans);
}

void showCfg() {
  Serial.printf("speed %.0f deg/s, %ld steps/turn, park %ld steps, v0.12 stop after %d dry pockets, driver UART %s, direction %s, beam idle level %s, totals: %lu beans (%lu long)\n",
                degPerSec, stepsPerRev, parkSteps, dryPockets, uartOk ? "on" : "off", dirFlip ? "flipped" : "normal", idleLevel ? "HIGH" : "LOW", beans, longBeans);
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
  Serial.println("\nJellybee first-spin test. Motor starts in 10 s.");
  showCfg();
  delay(10000);
  uartConnect();
  if (!uartOk) { Serial.println("no driver UART: motor stays off"); return; }
  int b = turn(stepsPerRev / POCKETS); b += finish(); Serial.printf("one pocket: %d bean(s)\n", b);
  delay(3000);
  b = turn(stepsPerRev); b += finish(); Serial.printf("one turn: %d bean(s)\n", b);
  motor(false);
  Serial.println("first-spin test done, motor off");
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
  if (cmd == "trace") traceBeam();
  else if (cmd == "d") dispense((int)arg);
  else if (cmd == "run") runPockets(max(1, (int)arg));
  else if (cmd == "p") { int b = turn(stepsPerRev / POCKETS); b += finish(); Serial.printf("one pocket: %d bean(s)\n", b); }
  else if (cmd == "t") { int b = turn((long)(arg / 360.0 * stepsPerRev)); finish(); Serial.printf("turned %.0f degrees: %d bean(s)\n", arg, b); }
  else if (cmd == "r") { int b = turn(stepsPerRev); finish(); Serial.printf("one turn: %d bean(s)\n", b); }
  else if (cmd == "s") { if (arg >= 5 && arg <= 720) degPerSec = arg; showCfg(); }
  else if (cmd == "spr") { if (arg >= 200 && arg <= 100000) stepsPerRev = (long)arg; showCfg(); }
  else if (cmd == "park") { parkSteps = (long)arg; showCfg(); }
  else if (cmd == "dir") { dirFlip = !dirFlip; showCfg(); }
  else if (cmd == "j") { turn(-stepsPerRev / 18); turn(stepsPerRev / 18); finish(); Serial.println("un-jam done"); }
  else if (cmd == "beam") { unsigned long t = millis(); int last = -1; while (millis() - t < 5000) { int v = digitalRead(PIN_BEAM); if (v != last) { Serial.println(v == idleLevel ? "clear" : "BLOCKED"); last = v; } } edgeTail = edgeHead; inBean = false; }
  else if (cmd == "zero") { beans = longBeans = shortPulses = 0; beanDurSum = beanDurN = 0; showCfg(); }
  else if (cmd == "dry") { if (arg >= 1 && arg <= 40) dryPockets = (int)arg; showCfg(); }
  else if (cmd == "uart") uartConnect();
  else if (cmd == "cur") { if (uartOk && arg >= 200 && arg <= 1600) { driver.rms_current((uint16_t)arg); Serial.printf("current %d mA\n", (int)arg); } else Serial.println("type uart first; 200 to 1600 mA"); }
  else if (cmd == "sg5") continuousTest();
  else if (cmd == "sg") sgTurn();
  else if (cmd == "cfg") showCfg();
  else if (cmd == "stop") { motor(false); Serial.println("stopped"); }
  else Serial.println("commands: d N | run N | p | r | s X | spr N | park N | dry N | dir | j | beam | trace | zero | cfg | stop | uart | cur N | sg | sg5");
}
