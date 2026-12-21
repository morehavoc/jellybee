// The motor task owns the motor, the driver UART and the beam state. Requests come in from the web server or the
// console (loop task), get an id and a history entry at once, and are finished here.
#include "dispense.h"
#include "motor.h"
#include "beam.h"
#include "leds.h"
#include "sound.h"
#include "power.h"
#include "settings.h"
#include "webhook.h"
#include "config.h"
#include "util.h"
#include <esp_random.h>

struct Job { int slot; int want; long steps; bool service; };   // slot < 0 = a plain service turn of `steps`

static QueueHandle_t jobs;
static volatile bool busy = false, maintenance = false;
static HistoryEntry hist[HISTORY_LEN];
static int histHead = 0, histCount = 0;                   // histHead = next slot to write
static uint32_t seq = 0;
static char bootTag[8];

bool dispenseBusy() { return busy || maintenance; }
void dispenseStop() { if (busy) motorRequestStop(); }

bool dispenseSetMaintenance(bool on) {
  StateLock l;
  if (on && busy) return false;
  maintenance = on;
  return true;
}

bool resetBeanCounts() {
  StateLock l;
  if (dispenseBusy()) return false;
  counters.today = counters.total = 0;
  counters.day = todayKey();
  histHead = histCount = 0;
  countersMarkDirty();
  settingsSaveIfIdle(false);
  return true;
}

static int histAdd(const HistoryEntry &e) {
  int slot = histHead;
  hist[slot] = e;
  histHead = (histHead + 1) % HISTORY_LEN;
  if (histCount < HISTORY_LEN) histCount++;
  return slot;
}

int historyCopy(HistoryEntry *out, int max) {
  StateLock l;
  int n = min(max, histCount);
  for (int i = 0; i < n; i++) out[i] = hist[(histHead - 1 - i + HISTORY_LEN) % HISTORY_LEN];
  return n;
}

bool historyLast(HistoryEntry &out) { return historyCopy(&out, 1) == 1; }

static bool historyFind(const char *id, HistoryEntry &out) {
  StateLock l;
  for (int i = 0; i < histCount; i++) {
    const HistoryEntry &e = hist[(histHead - 1 - i + HISTORY_LEN) % HISTORY_LEN];
    if (!strcmp(e.id, id)) { out = e; return true; }
  }
  return false;
}

bool dispenseWait(const char *id, uint32_t maxMs, HistoryEntry &out) {
  uint32_t t0 = millis();
  while (historyFind(id, out) && !strcmp(out.status, "running")) {
    if (millis() - t0 >= maxMs) return false;
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  return true;
}

static HistoryEntry newEntry(const DispenseRequest &req, const char *status) {
  HistoryEntry e{};
  snprintf(e.id, sizeof e.id, "%s-%lu", bootTag, (unsigned long)++seq);
  time_t now = time(nullptr);
  e.epoch = now > 1700000000 ? (uint32_t)now : 0;
  e.uptimeS = millis() / 1000;
  e.requested = req.count;
  e.chance = req.chance;
  strlcpy(e.status, status, sizeof e.status);
  strlcpy(e.source, req.source.length() ? req.source.c_str() : "unknown", sizeof e.source);
  strlcpy(e.reason, req.reason.c_str(), sizeof e.reason);
  return e;
}

// Webhook and sound for a finished entry. Refusals that never moved anything are not reported outward.
static void announce(const HistoryEntry &e, bool service) {
  bool miss = !strcmp(e.status, "miss");
  if (e.beans > 0) soundPlay(SOUND_CHIME);
  else if (miss) soundPlay(SOUND_MISS);
  if (!service && (miss || !strcmp(e.status, "ok") || e.beans > 0)) webhookQueue(e);
}

StartResult dispenseStart(const DispenseRequest &req) {
  StartResult r;
  StateLock l;
  if (busy || maintenance) { r.http = 409; r.error = "Busy: one dispense at a time. Try again when it finishes."; return r; }
  int perCall = req.service ? HARD_MAX_PER_CALL : settings.perCallMax;
  if (req.count < 1 || req.count > perCall) {
    r.http = 400; r.error = "count must be 1 to " + String(perCall) + " (the per-call max)."; return r;
  }
  if (!req.service) {
    rollDayIfNeeded();
    if ((int)counters.today + req.count > settings.dailyCap) {
      int left = max(0, settings.dailyCap - (int)counters.today);
      r.http = 429;
      r.error = "Daily cap: " + String(counters.today) + " of " + String(settings.dailyCap) + " beans used today, " +
                String(left) + " left. Ask for " + String(left) + " or fewer, or try tomorrow.";
      return r;
    }
  }
  if (powerLow()) {
    r.entry = newEntry(req, "low_power");
    snprintf(r.entry.detail, sizeof r.entry.detail, "Input is %.1f V: needs a USB-C charger that gives 9 V.", powerVolts());
    histAdd(r.entry);
    r.http = 503; r.error = r.entry.detail; return r;
  }
  if (req.chance >= 0 && req.chance < 1 && (esp_random() / 4294967296.0) >= req.chance) {
    r.entry = newEntry(req, "miss");
    snprintf(r.entry.detail, sizeof r.entry.detail, "The roll missed (chance %.2f): no beans this time.", req.chance);
    histAdd(r.entry);
    announce(r.entry, req.service);
    r.http = 200; return r;
  }
  r.entry = newEntry(req, "running");
  strlcpy(r.entry.detail, "Dispensing...", sizeof r.entry.detail);
  Job j = { histAdd(r.entry), req.count, 0, req.service };
  motorArmJob(); // latch any Stop from queue time through driver setup
  busy = true;
  xQueueSend(jobs, &j, 0);
  r.http = 202;
  return r;
}

bool dispenseServiceTurn(long steps) {
  StateLock l;
  if (busy || maintenance) { logf("busy\n"); return false; }
  busy = true;
  Job j = { -1, 0, steps, true };
  if (xQueueSend(jobs, &j, 0) == pdTRUE) return true;
  busy = false;
  return false;
}

bool queueDejam(int level) {
  StateLock l;
  if (dispenseBusy() || level < 1 || level > 3 || uxQueueSpacesAvailable(jobs) == 0) return false;
  DispenseRequest req{};
  req.source = "Debug";
  req.reason = "De-jam level " + String(level);
  req.chance = -1;
  HistoryEntry e = newEntry(req, "running");
  strlcpy(e.detail, "Manual de-jam in progress", sizeof e.detail);
  motorArmJob();
  busy = true;
  Job job = { histAdd(e), 0, level, true };
  if (xQueueSend(jobs, &job, 0) == pdTRUE) return true;
  busy = false;
  return false;
}

static void runDispense(const Job &j) {
  ledsSetDispensing(true);
  HistoryEntry e{};
  { StateLock l; e = hist[j.slot]; }
  MoveResult m;
  const char *status;
  char detail[96];
  if (!beamClear()) {
    status = "beam_blocked";
    strlcpy(detail, "The bean sensor is blocked: clear the chute and try again.", sizeof detail);
  } else if (!motorDriverConfigure()) {
    status = "driver_error";
    strlcpy(detail, "The motor driver is not answering: check the 9 V power.", sizeof detail);
  } else if (j.service && j.want == 0) {
    m = motorDejam(j.steps);
    e.motorRun = true;
    e.minSum = -1;
    e.recoveries = m.recoveries;
    status = m.driverFault ? "driver_error" : m.stopped ? "stopped" : "recovery_done";
    snprintf(detail, sizeof detail, "De-jam %ld %s. %d detected. Check wheel.", j.steps,
      m.driverFault ? "driver fault" : m.stopped ? "stopped" : "finished", m.counted);
  } else {
    m = motorDispense(j.want);
    e.motorRun = true;
    e.dryRecoveries = m.dryRecoveries;
    e.samples = m.samples;
    e.minSum = m.minSum;
    e.recoveries = m.recoveries;
    if (m.solid)            { status = "jammed";  snprintf(detail, sizeof detail, "Jammed: %d of %d beans, then stuck. Needs a hand.", m.counted, j.want); }
    else if (m.driverFault && m.stopped) {
      status = "driver_error"; strlcpy(detail, "Driver lost during recovery.", sizeof detail);
    }
    else if (m.driverFault) { status = "driver_error"; snprintf(detail, sizeof detail, "Invalid motor load %u after %ld microsteps (%d beans).", m.loadReading, m.steps, m.counted); }
    else if (m.stopped)     { status = "stopped"; snprintf(detail, sizeof detail, "Stopped after %d beans.", m.counted); }
    else if (m.counted >= j.want) { status = "ok"; snprintf(detail, sizeof detail, "%d bean%s.", m.counted, m.counted == 1 ? "" : "s"); }
    else if (m.dry)         { status = "empty";   snprintf(detail, sizeof detail, "Only %d of %d: no further drops after recovery. Check hopper, wheel and sensor.", m.counted, j.want); }
    else                    { status = "timeout"; snprintf(detail, sizeof detail, "Only %d of %d before the travel limit: delivery uncertain.", m.counted, j.want); }
  }
  ledsSetDispensing(false);
  if (!strcmp(status, "jammed")) ledsSetError(LED_ERR_JAM);
  if (!strcmp(status, "empty")) ledsSetError(LED_ERR_EMPTY);
  {
    StateLock l;
    rollDayIfNeeded();
    counters.today += m.counted;
    counters.total += m.counted;
    countersMarkDirty();
    e.beans = m.counted;
    strlcpy(e.status, status, sizeof e.status);
    strlcpy(e.detail, detail, sizeof e.detail);
    if (!strcmp(hist[j.slot].id, e.id)) hist[j.slot] = e;   // the ring cannot wrap during one job, but be sure
    busy = false;
  }
  logf("dispense %s: %s %s\n", e.id, status, detail);
  announce(e, j.service);
}

static void motorTask(void *) {
  Job j;
  for (;;) {
    if (xQueueReceive(jobs, &j, pdMS_TO_TICKS(50)) != pdTRUE) { beamNewBeans(); continue; }   // keep edges drained
    if (j.slot >= 0) { runDispense(j); continue; }
    if (motorDriverConfigure()) {
      // USB is disconnected on main power. logf skips its arguments without a host.
      const int beans = motorTurnPlain(j.steps);
      logf("service turn: %d bean(s)\n", beans);
    } else {
      logf("service turn refused: driver not answering\n");
    }
    busy = false;
  }
}

void dispenseBegin() {
  snprintf(bootTag, sizeof bootTag, "%06lx", (unsigned long)(esp_random() & 0xFFFFFF));
  jobs = xQueueCreate(2, sizeof(Job));
  // Above lwIP (18) so network traffic waits for the step loop, which sleeps between steps anyway; Wi-Fi (23)
  // still preempts, and the step clock recovers from that.
  xTaskCreate(motorTask, "motor", 6144, nullptr, 20, nullptr);
}
