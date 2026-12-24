// Port of bench v0.12: same speeds, ramp, jam ladder, budgets and thresholds. The differences are only about
// sharing one CPU with Wi-Fi: the step wait sleeps when there is time to, and a stop is a flag instead of a keypress.
#include "motor.h"
#include "beam.h"
#include "config.h"
#include "util.h"
#include <TMCStepper.h>

static TMC2209Stepper driver(&Serial1, 0.11f, 0);   // BigTreeTech V1.3: 0.11 ohm sense, address 0
static bool uartOk = false;
static bool motorOn = false;
static long stepPos = 0;
static volatile bool stopFlag = false;
static bool wentDry = false, watchJam = false, sgFault = false;
static int  wWindow[SG_WINDOW], wSamples = 0, wSum = 0;
static int sampleCount, minSum;
static unsigned faultReading = 0;

static uint32_t stepIntervalUs() { return (uint32_t)(1000000.0f / (DEG_PER_SEC / 360.0f * STEPS_PER_REV)); }

// The driver tunes its quiet mode while standing still with current on, so wait before the first step.
static void motor(bool on) {
  if (on && !motorOn) { digitalWrite(PIN_EN, LOW); vTaskDelay(pdMS_TO_TICKS(ENABLE_SETTLE_MS)); }
  if (!on) digitalWrite(PIN_EN, HIGH);
  motorOn = on;
}

void motorBegin() {
  pinMode(PIN_EN, OUTPUT); digitalWrite(PIN_EN, HIGH);    // motor off before anything else
  pinMode(PIN_STEP, OUTPUT); digitalWrite(PIN_STEP, LOW);
  pinMode(PIN_DIR, OUTPUT);
  Serial1.begin(115200, SERIAL_8N1, PIN_UART_RX, PIN_UART_TX);
}

// Applied before every dispense: if the driver browned out it has forgotten its registers and would run on the
// current screw in the wrong mode, and StallGuard only works in quiet mode.
bool motorDriverConfigure() {
  driver.begin();
  uint8_t r = driver.test_connection();   // 0 = ok
  uartOk = (r == 0);
  if (!uartOk) { logf("driver UART: no answer (code %u)\n", r); return false; }
  driver.toff(4); driver.microsteps(8); driver.pwm_autoscale(true); driver.en_spreadCycle(false);
  driver.rms_current(MOTOR_MA); driver.TCOOLTHRS(0xFFFFF); driver.SGTHRS(0);
  return true;
}

bool motorDriverOk() { return uartOk; }
void motorRequestStop() { stopFlag = true; }

// Wait for the next step time. Beans are processed while waiting so the dry-pocket count stays exact.
static int waitStep(uint32_t tNext, long &sinceBean) {
  int got = 0;
  for (;;) {
    int b = beamNewBeans();
    if (b) { got += b; sinceBean = 0; }
    long rem = (long)(tNext - micros());
    if (rem <= 0) return got;
    if (rem > (long)STEP_SPIN_MARGIN_US) vTaskDelay(1);
  }
}

// Turn `steps` forward (negative = back) with a short ramp; returns beans counted on the way.
// stopAfterBeans > 0 stops once that many are counted, or after DRY_POCKETS pockets without one.
// watch: a forward move samples StallGuard and stops with watchJam set when the rolling mean trips.
static int turn(long steps, int stopAfterBeans = 0, bool watch = false) {
  bool fwd = steps >= 0; long n = labs(steps);
  digitalWrite(PIN_DIR, fwd ? HIGH : LOW);
  motor(true);
  uint32_t cruise = stepIntervalUs(), iv = cruise * 4;
  long sinceBean = 0, dryLimit = (long)DRY_POCKETS * STEPS_PER_REV / POCKETS;
  int got = 0; wentDry = false;
  uint32_t tNext = micros();
  // Time the first load sample from motion start, excluding idle and enable settle.
  uint32_t lastSg = millis();
  bool watching = watch && uartOk && fwd;
  for (long i = 0; i < n && !stopFlag; i++) {
    digitalWrite(PIN_STEP, HIGH); delayMicroseconds(4); digitalWrite(PIN_STEP, LOW);
    stepPos += fwd ? 1 : -1;
    if (iv > cruise) iv -= (iv - cruise) / 12 + 1;           // ramp up
    tNext += iv;                                             // fixed clock: one slow pass does not stretch the move
    sinceBean++;
    got += waitStep(tNext, sinceBean);
    // If something held the CPU for longer than a whole step, restart the clock rather than fire a burst of
    // catch-up steps the motor could not follow (never happened on the bench, which had no Wi-Fi).
    if ((long)(micros() - tNext) > (long)iv) tNext = micros();
    if (watching && millis() - lastSg >= 100) {
      lastSg = millis();
      unsigned v = driver.SG_RESULT();
      if (!v || v > 1023) { logf("invalid load reading %u: driver lost?\n", v); motor(false); faultReading = v; sgFault = true; stopFlag = true; break; }
      int slot = wSamples++ % SG_WINDOW;
      wSum -= wWindow[slot]; wWindow[slot] = v; wSum += v;
      ++sampleCount;
      if (wSamples >= SG_WINDOW && (minSum < 0 || wSum < minSum)) minSum = wSum;
      if (wSamples >= SG_WINDOW && SG_TRIP_ON && wSum < SG_TRIP_MEAN * SG_WINDOW) {
        logf("watch jam at %ld (sum %d)\n", stepPos, wSum);
        motor(false); watchJam = true; break;
      }
    }
    if (stopAfterBeans && got >= stopAfterBeans) break;
    if (stopAfterBeans && fwd && sinceBean >= dryLimit) { wentDry = true; break; }
  }
  return got;
}

static void pause(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

// Escalating anti-jam: 1 = short reverse, 2 = shimmy, 3 = back 90 deg and return, 4 = back 90 deg and stay there
// (the retry comes at the pinch from two pockets away), 5 = wide shimmy.
// Beans that fall while clearing are delivered, so they count.
static bool recoveryFault = false;
static bool abortRecovery() {
  if (stopFlag) return true;
  if (!driver.test_connection()) return false;
  motor(false);
  recoveryFault = stopFlag = true;
  return true;
}
static int recoverJam(int level, int target = 0) {
  recoveryFault = false;
  int got = 0;
  auto move = [&](long steps, int settle) {
    if (stopFlag) return false;
    got += turn(steps, target ? target - got : 0);
    motor(false);
    if (!stopFlag) pause(settle);
    got += beamNewBeans();
    return !stopFlag && (!target || got < target);
  };
  if (level <= 1) {
    move(-STEPS_PER_REV / 8, 300);
  } else if (level == 2) {
    for (int c = 0; c < 3; c++) {
      if (!move(-STEPS_PER_REV / 12, 200) || abortRecovery()) break;
      if (!move(+STEPS_PER_REV / 12, 200) || abortRecovery()) break;
    }
  } else if (level == 4) {
    move(-STEPS_PER_REV / 4, 500);
  } else if (level >= 5) {
    for (int c = 0; c < 4; c++) {
      if (!move(-STEPS_PER_REV / 6, 200) || abortRecovery()) break;
      if (!move(+STEPS_PER_REV / 9, 200) || abortRecovery()) break;
    }
  } else if (move(-STEPS_PER_REV / 4, 500) && !abortRecovery()) {
    move(+STEPS_PER_REV / 4, 300);
  }
  return got;
}

// Let a falling bean pass the beam, then motor off.
static int finish() { pause(LATE_BEAN_MS); int late = beamNewBeans(); motor(false); return late; }

#ifdef JB_BENCH
static char lastJog[160] = "No jog since restart";
String jogReport() { StateLock l; return String(lastJog); }
#endif
void motorArmJob() { stopFlag = false; }
MoveResult motorDejam(int level) {
  MoveResult r;
  if (stopFlag || level < 1 || level > 3) { r.stopped = true; return r; }
  beamDiscardEdges();
  uint32_t before = beamBeans;
  r.recoveries = 1;
  recoverJam(level);
  finish();
  r.counted = beamBeans - before;
  r.driverFault = recoveryFault;
  r.stopped = stopFlag && !recoveryFault;
  return r;
}
int motorTurnPlain(long steps) {
  stopFlag = false;
  beamDiscardEdges();
  uint32_t before = beamBeans;
#ifdef JB_BENCH
  digitalWrite(PIN_DIR, steps >= 0 ? HIGH : LOW);
  motor(true);
  const bool disabled = driver.enn();
  const unsigned start = driver.MSCNT();
  const long origin = stepPos;
#endif
  turn(steps);
#ifdef JB_BENCH
  const unsigned end = driver.MSCNT();
  const unsigned flags = driver.DRV_STATUS();
#endif
  finish();
#ifdef JB_BENCH
  { StateLock l;
    snprintf(lastJog, sizeof lastJog, "Jog at %lu s, %ld pulses, enable %s, MSCNT %u to %u, DRV %08X",
      (unsigned long)(millis()/1000), stepPos-origin, disabled?"off":"on", start, end, flags);
  }
#endif
  stopFlag = false;
  return beamBeans - before;
}

// One shared ladder per request. Each retry restores at most four pitches of lost travel.
MoveResult motorDispense(int want) {
  MoveResult r; r.want = want;
  sampleCount = 0; minSum = -1;
  sgFault = false;
  beamDiscardEdges();
  uint32_t before = beamBeans;
  long pitch = STEPS_PER_REV / POCKETS;
  long budget = (want + BUDGET_EXTRA_POCKETS) * pitch;
  long start = stepPos;
  int seen = 0, level = 0, trips = 0;
  recoveryFault = false;
  bool solid = false, dry = false;
  // Once per accepted dispense. Keep the beam armed through the direction change.
  if (!stopFlag && want > 0) {
    seen = turn(-PRE_REVERSE_STEPS, want);
    if (!stopFlag) pause(PRE_PAUSE_MS);
    seen += beamNewBeans();
  }
  bool park = false;
  while (seen < want && !stopFlag) {
    long remaining = budget - (stepPos - start);
    if (remaining <= 0) break;
    watchJam = false; wSamples = wSum = 0;
    memset(wWindow, 0, sizeof wWindow);
    const long segmentStart = stepPos;
    seen += turn(remaining, want - seen, true);
    if (stopFlag) break;
    if (seen >= want) { park = !watchJam; break; }
    const bool missing = wentDry && !watchJam;
    if (!watchJam && !missing) break;

    // Allow a late bean to arrive before deciding to move again.
    motor(false);
    pause(LATE_BEAN_MS);
    int late = beamNewBeans();
    seen += late;
    if (seen >= want || stopFlag) break;
    if (!beamClear()) { solid = true; break; }
    if (missing && late) continue;
    if (watchJam) ++trips;
    if (trips >= JAM_MAX_TRIPS || level >= JAM_LADDER_MAX) {
      solid = !missing || trips > 0;   // a load trip earlier in this request means a jam, not an empty hopper
      dry = !solid;
      break;
    }
    if (abortRecovery()) break;
    ++level;
    ++r.recoveries;
    if (missing) ++r.dryRecoveries;
    budget += min(stepPos - segmentStart, DRY_POCKETS * pitch);
    seen += recoverJam(level, want - seen);
    if (stopFlag || seen >= want) break;
    if (!beamClear()) { solid = true; break; }
    if (abortRecovery()) break;
  }
  long remaining = budget - (stepPos - start);
  if (park && !stopFlag && PARK_STEPS > 0 && remaining > 0)
    turn(min(remaining, PARK_STEPS));
  r.stopped = stopFlag && !sgFault;
  r.samples = sampleCount; r.minSum = minSum;
  r.driverFault = sgFault || recoveryFault;
  if (sgFault) r.loadReading = faultReading;
  finish();
  stopFlag = false;
  r.counted = beamBeans - before;
  r.steps = stepPos - start; r.budget = budget; r.trips = trips;
  r.solid = solid; r.dry = dry && seen < want;
  logf("asked %d, detected %d, steps %ld/%ld, trips %d, shorts %lu, lostEdges %lu%s\n", want, r.counted, r.steps,
       budget, trips, (unsigned long)beamShortPulses, (unsigned long)beamLostEdges, solid ? " JAMMED SOLID" : "");
  return r;
}
