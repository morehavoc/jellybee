# Jellybee v0.5: what the simulation did and did not show (2026-12-05)

His first test with real beans (hand-turned, printed v0.4) jammed when a bean was caught between an agitator arm and the
edge of the guard. The simulation had not predicted that. This folder is the follow-up.

## Why it missed the jam
1. **It cannot stall.** The disc and cone turn at a fixed speed with unlimited force. A real motor stops on a wedged
   bean; the simulation shoves the bean through or aside.
2. **Its beans slip where real ones lock.** They are perfectly smooth ellipsoids with a guessed friction. A jam needs a
   bean to wedge and stay wedged, which depends on the candy shell's real friction and shape.
3. **It measured the wrong thing.** The only jam signal was "a bean squashed under the guard". Nothing looked for a bean
   caught between a moving part and a fixed part.

## What was added, and what it found
A pinch detector: a bean pressed more than 0.7 mm into a moving part and a fixed part at the same moment counts as a
pinch. Runs are 150 beans, 8 s, 90 deg/s unless noted.

| Design | Bean friction | Pinches per run | Doubles |
|---|---|---|---|
| As printed (arms, flat guard) | 0.35 | 0, 0; 1 with 300 beans | 1, 0; 2 with 300 beans |
| As printed (arms, flat guard) | 0.7 (sticky) | 0, 0 | 0, 1 |
| v0.5 (no arms, triangular ribs, ramped guard) | 0.35 | 1, 0; 1 with 300 beans | 0, 0; 0 with 300 beans |
| v0.5 | 0.7 (sticky) | 1, 4 | 2, 1 |
| Variant: guard's inner face follows the cone (dropped) | 0.35 | 35, 28, 26; 23 with 300 beans | 0 |

- **It still does not reproduce his jam.** The as-printed design shows almost no pinches, even with sticky beans. So
  this simulation is not a jam predictor, and it says nothing either way about whether v0.5 jams less. Real beans decide.
- It did separate one bad idea: wrapping the guard round the cone made about 30 pinches a run, so that was dropped.
- Metering is unchanged by v0.5: nearly every pocket gives one bean, and every bean that left the disc reached the dish.

Use the simulation to compare pocket, guard and chute geometry. Do not use it to sign off on jams.

Files: printed-*.json, new-*.json (v0.5), *-sticky-* (friction 0.7), wrapped-guard/ (the dropped variant).
