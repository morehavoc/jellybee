"""Motion check: turn everything on the shaft through a full turn and test it against everything that stands still.
  .venv/bin/python motion_check.py [step_deg]
Prints any overlap (mm3) per angle and the smallest gap found between each moving/fixed pair that comes close."""
import sys, json, os
import jellybee as J
from build123d import Rot
step = float(sys.argv[1]) if len(sys.argv) > 1 else 5.0
moving = ["disc", "cone", "trim_wire", "bee_body", "bee_wings", "bee_stripes", "shaft", "coupler"]
fixed = ["trim_crown", "deck", "glass_tube", "glass_jar", "chute", "motor_mount", "trim_plinth", "sensor_beam"]
hits, gaps = [], {}
a = 0.0
while a < 360:
    for m in moving:
        s = Rot(0, 0, -a) * J.parts[m]          # clockwise seen from above
        for f in fixed:
            F = J.parts[f]
            b1, b2 = s.bounding_box(), F.bounding_box()
            if b1.min.Z > b2.max.Z + 3 or b2.min.Z > b1.max.Z + 3: continue
            v = (s & F).volume
            if v > 0.01: hits.append((a, m, f, round(v, 2)))
            if a % 15 == 0 and (m, f) in (("disc", "trim_crown"), ("disc", "deck"), ("cone", "trim_crown"), ("cone", "glass_tube"), ("coupler", "deck"), ("coupler", "motor_mount"), ("coupler", "chute")):
                d = s.distance_to(F)
                gaps[(m, f)] = min(gaps.get((m, f), 1e9), d)
    a += step
print("OVERLAPS:", hits or "none over a full turn at %g deg steps" % step)
for k, v in gaps.items(): print("min gap %s / %s: %.2f mm" % (k[0], k[1], v))
json.dump(dict(step=step, overlaps=hits, min_gaps={"/".join(k): round(v, 2) for k, v in gaps.items()}), open(os.path.join(J.OUT, "motion-check.json"), "w"), indent=1)
