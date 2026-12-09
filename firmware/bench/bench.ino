// Jellybee bench-test firmware (v0.4): turn the metering disc from the motor and count beans through the break-beam.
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
//   dry N    pockets with no bean before it assumes a jam and un-jams itself (default 3; up to 3 tries)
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
const unsigned long MIN_BEAN_US  = 1500;      // shorter blips are noise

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
// The driver tunes its quiet mode while standing still with current on, so give it 300 ms after switching on
// before the first step (v0.2 waited 5 ms and the first real move rattled).
void motor(bool on) { if (on && !motorOn) { digitalWrite(PIN_EN, LOW); delay(300); } if (!on) digitalWrite(PIN_EN, HIGH); motorOn = on; }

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
  unsigned long cruise = stepIntervalUs(), iv = cruise * 4;
  long sinceBean = 0, dryLimit = (long)dryPockets * stepsPerRev / POCKETS;
  int got = 0; wentDry = false;
  unsigned long tNext = micros(), lastPoll = millis();
  for (long i = 0; i < n && !stopFlag; i++) {
    digitalWrite(PIN_STEP, HIGH); delayMicroseconds(4); digitalWrite(PIN_STEP, LOW);
    stepPos += fwd ? 1 : -1;
    if (iv > cruise) iv -= (iv - cruise) / 12 + 1;           // ramp up
    tNext += iv;                                             // steps are scheduled on a fixed clock, so one slow loop cannot bunch them
    sinceBean++;
    while ((long)(tNext - micros()) > 0) { int b = newBeans(); if (b) { got += b; sinceBean = 0; } }
    if (millis() - lastPoll > 150) { lastPoll = millis(); pollStop(); }
    if (stopAfterBeans && got >= stopAfterBeans) break;
    if (stopAfterBeans && fwd && sinceBean > dryLimit) { wentDry = true; break; }
  }
  return got;
}

void finish() { delay(400); newBeans(); motor(false); stopFlag = false; }   // let a falling bean pass the beam, then motor off

// Un-jam, the way it worked by hand (2026-12-05): stop, back up a little, shimmy, go forward again.
int unjam() {
  Serial.println("  no bean for a while: un-jamming (back, shimmy, forward)");
  motor(false); delay(300);
  long d20 = stepsPerRev / 18, d8 = stepsPerRev / 45;
  int got = turn(-d20);
  for (int k = 0; k < 3 && !stopFlag; k++) { got += turn(d8); got += turn(-d8); }
  return got;
}

void dispense(int want) {
  Serial.printf("dispensing %d\n", want);
  unsigned long before = beans;
  int tries = 0;
  while ((long)(beans - before) < want && !stopFlag) {
    turn(stepsPerRev * 50L, want - (int)(beans - before));     // stops at the count, when it runs dry, or on a key press
    if (!wentDry) break;
    if (++tries > 3) { Serial.println("  still nothing after 3 un-jams: empty, or properly jammed"); break; }
    unjam();
  }
  if ((long)(beans - before) >= want) turn(parkSteps);         // park with the exit between two pockets
  finish();
  long got = beans - before;
  Serial.printf("asked %d, counted %ld%s%s\n", want, got, got == want ? "" : got > want ? "  (over: a double on the last pocket)" : "  (short)",
                tries ? "  [un-jammed on the way]" : "");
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

void sgTurn() {
  if (!uartOk) { Serial.println("type uart first"); return; }
  Serial.printf("one turn at %.0f deg/s; load reading every 0.1 s (lower = more load). Hold the disc partway to see it change.\n", degPerSec);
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
  finish();
  Serial.printf("pockets %d: none %d, one %d, two %d, three+ %d; beans %ld; long pulses so far %lu\n", n, hist[0], hist[1], hist[2], hist[3], total, longBeans);
}

void showCfg() {
  Serial.printf("speed %.0f deg/s, %ld steps/turn, park %ld steps, un-jam after %d dry pockets, driver UART %s, direction %s, beam idle level %s, totals: %lu beans (%lu long)\n",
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
  else if (cmd == "t") { int b = turn((long)(arg / 360.0 * stepsPerRev)); finish(); Serial.printf("turned %.0f degrees: %d bean(s)\n", arg, b); }
  else if (cmd == "r") { int b = turn(stepsPerRev); finish(); Serial.printf("one turn: %d bean(s)\n", b); }
  else if (cmd == "s") { if (arg >= 5 && arg <= 720) degPerSec = arg; showCfg(); }
  else if (cmd == "spr") { if (arg >= 200) stepsPerRev = (long)arg; showCfg(); }
  else if (cmd == "park") { parkSteps = (long)arg; showCfg(); }
  else if (cmd == "dir") { dirFlip = !dirFlip; showCfg(); }
  else if (cmd == "j") { turn(-stepsPerRev / 18); turn(stepsPerRev / 18); finish(); Serial.println("un-jam done"); }
  else if (cmd == "beam") { unsigned long t = millis(); int last = -1; while (millis() - t < 5000) { int v = digitalRead(PIN_BEAM); if (v != last) { Serial.println(v == idleLevel ? "clear" : "BLOCKED"); last = v; } } edgeTail = edgeHead; inBean = false; }
  else if (cmd == "zero") { beans = longBeans = 0; beanDurSum = beanDurN = 0; showCfg(); }
  else if (cmd == "dry") { if (arg >= 1) dryPockets = (int)arg; showCfg(); }
  else if (cmd == "uart") uartConnect();
  else if (cmd == "cur") { if (uartOk && arg >= 200 && arg <= 1600) { driver.rms_current((uint16_t)arg); Serial.printf("current %d mA\n", (int)arg); } else Serial.println("type uart first; 200 to 1600 mA"); }
  else if (cmd == "sg") sgTurn();
  else if (cmd == "cfg") showCfg();
  else if (cmd == "stop") { motor(false); Serial.println("stopped"); }
  else Serial.println("commands: d N | run N | p | r | s X | spr N | park N | dry N | dir | j | beam | zero | cfg | stop | uart | cur N | sg");
}
