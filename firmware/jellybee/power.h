// Input-voltage sense on D0: is the USB-C charger giving us 9 V?
#pragma once

void  powerBegin();
void  powerUpdate();      // call from loop(); samples every 250 ms
float powerVolts();       // smoothed 9 V rail reading
bool  powerLow();         // under VMIN_MOTOR (with hysteresis): the motor must not run
