// MAX98357A chime over I2S (D8 BCLK, D9 LRC, D10 DIN), as proven by chime/chime.ino.
#pragma once

enum Sound { SOUND_CHIME, SOUND_MISS, SOUND_PREVIEW };   // preview = the chime, even when muted

void soundBegin();             // render the sounds, then start I2S and the player task; settings must be loaded first
void soundPlay(Sound s);       // queue a sound; respects mute and volume at the moment it plays
bool soundOk();
