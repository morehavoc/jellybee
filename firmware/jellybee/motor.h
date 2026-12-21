// Stepper, TMC2209 driver and the dispense routine, ported from bench v0.12.
// Everything here runs on the motor task only (dispense.cpp), so none of it needs locking.
#pragma once
#include <Arduino.h>

struct MoveResult {
  int  want = 0;
  int  counted = 0;        // beans the beam counted from start to the end of the settle wait (includes recovery beans)
  long steps = 0, budget = 0;
  int dryRecoveries = 0;
  int samples = 0, minSum = -1, recoveries = 0;
  int  trips = 0;          // StallGuard jam trips
  bool solid = false;      // anti-jam ladder exhausted: needs a hand
  bool dry = false;        // DRY_POCKETS pockets with no bean: hopper empty (or beam blind)
  bool stopped = false;    // stop requested (console or API)
  unsigned loadReading = 0;
  bool driverFault = false; // invalid StallGuard sample
};

#ifdef JB_BENCH
String jogReport();
#endif
void motorBegin();                 // pins (motor off) and Serial1 for the driver
bool motorDriverConfigure();       // (re)apply quiet mode, 8 microsteps, 1000 mA; false = driver not answering
bool motorDriverOk();
void motorRequestStop();
void motorArmJob();
MoveResult motorDejam(int level);
MoveResult motorDispense(int want);   // bench dispense(): needs a clear beam and a configured driver
int  motorTurnPlain(long steps);      // service moves (console p / r); returns beans counted
