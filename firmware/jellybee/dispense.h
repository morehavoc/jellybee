// Dispense jobs: one at a time, run on the motor task; results go into a RAM history ring.
#pragma once
#include <Arduino.h>

// Plain struct with no initialisers, so the 50-entry ring sits in zeroed RAM instead of taking flash.
struct HistoryEntry {
  char     id[16];
  uint32_t epoch;              // unix time when started, 0 if the clock was not set yet
  uint32_t uptimeS;
  int16_t  requested;
  int16_t  beans;              // counted by the beam
  int16_t dryRecoveries, samples, minSum, recoveries;
  bool motorRun;
  float    chance;             // -1 = not a roll
  char     status[16];         // running ok miss jammed empty timeout stopped driver_error low_power beam_blocked
  char     source[32];
  char     reason[96];
  char     detail[96];         // a human sentence for the page
};

struct DispenseRequest {
  int    count = 0;
  float  chance = -1;          // 0..1, or -1 for "always"
  String source, reason;
  bool   service = false;      // console: skips the caps and the webhook
};

struct StartResult {
  int    http = 500;           // 202 started, 200 finished already (a missed roll), 4xx/503 refused
  String error;                // set when refused
  HistoryEntry entry{};        // the history entry (refusals that never touch the motor have none: id is empty)
};

bool queueDejam(int level);
void dispenseBegin();                                  // creates the motor task
StartResult dispenseStart(const DispenseRequest &req);
bool dispenseWait(const char *id, uint32_t maxMs, HistoryEntry &out);   // true when finished
bool dispenseBusy();
bool dispenseSetMaintenance(bool on);                  // OTA: blocks dispensing; false if a dispense is running
void dispenseStop();
bool dispenseServiceTurn(long steps);                  // console p / r
int  historyCopy(HistoryEntry *out, int max);          // newest first
bool resetBeanCounts();
bool historyLast(HistoryEntry &out);
