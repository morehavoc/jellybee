// Outgoing webhook after each dispense (Beeminder datapoint or plain JSON POST). See webhook.cpp.
#pragma once
#include "dispense.h"

void webhookBegin();
void webhookQueue(const HistoryEntry &e);   // never blocks; drops the event if the queue is full
String webhookLastResult();                 // for the status page
