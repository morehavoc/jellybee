// Break-beam bean counter (bench v0.12 logic): the interrupt only records edges; beamNewBeans() turns them into beans.
#pragma once
#include <Arduino.h>

void beamBegin();                 // learn the idle (clear) level and attach the interrupt; the beam must be clear
int  beamNewBeans();              // process recorded edges; returns beans finished since the last call
bool beamClear();                 // nothing in the beam right now
void beamDiscardEdges();          // forget edges from before a move
int  beamIdleLevel();

extern volatile uint32_t beamBeans;        // every bean the beam has ever counted since boot (LED flash watches it)
extern volatile uint32_t beamLongBeans, beamShortPulses, beamLostEdges;
