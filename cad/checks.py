"""Pre-print checks on the Jellybee model. .venv/bin/python checks.py  -> prints a report and writes checks.json beside the STLs.
1 insert walls  2 screw lengths  3 tool access  4 assembly sweeps  5 overhangs per print orientation  6 bean gaps"""
import os, json, math, struct
import numpy as np
import jellybee as J
from build123d import *
P, p = J.P, J.p
R = {}
def cylz(r, h, x, y, z0): return Pos(x, y, z0) * Cylinder(r, h, align=(Align.CENTER, Align.CENTER, Align.MIN))

# ---- 1. plastic round every heat-set insert: a 1.6 mm sleeve round the hole, over the insert's length, must be solid ----
WALL = 1.6
ins = []
for i, (x, y) in enumerate(J.POSTS): ins.append((f"post {i+1} top", "trim_plinth", cylz, (x, y, J.DECK_B - J.INS_L)))
for i, (x, y) in enumerate(J.HANGERS): ins.append((f"hanger pillar {i+1} top", "motor_mount", cylz, (x, y, J.DECK_B - J.INS_L)))
for i, (x, y) in enumerate(J.CROWN_SCREWS): ins.append((f"deck top, crown {i+1}", "deck", cylz, (x, y, J.TOP - J.INS_L)))
for i, (x, y) in enumerate(J.CHUTE_SCREWS): ins.append((f"deck underside, chute {i+1}", "deck", cylz, (x, y, J.DECK_B)))
for i, (x, y) in enumerate(J.BOSSES): ins.append((f"shell boss {i+1}", "shell", cylz, (x, y, p.plinth_h)))
rows = []
for name, part, f, (x, y, z0) in ins:
    sleeve = f(J.INS_D / 2 + WALL, J.INS_L, x, y, z0) - f(J.INS_D / 2 + 0.01, J.INS_L + 2, x, y, z0 - 1)
    frac = (sleeve & J.parts[part]).volume / sleeve.volume
    rows.append((name, round(frac, 3)))
# hub: radial insert
hub_sleeve = J.REST * (Pos(0, J.HUB_R - 4.4, J.SET_Z) * Rot(-90, 0, 0) * (Cylinder(J.INS_D / 2 + WALL, 4.4, align=(Align.CENTER, Align.CENTER, Align.MIN))
                                                                         - Cylinder(J.INS_D / 2 + 0.01, 6, align=(Align.CENTER, Align.CENTER, Align.MIN))))
hub_solid = J.REST * (Pos(0, 0, J.HUB_Z) * Cylinder(J.HUB_R + 5, J.HUB_H, align=(Align.CENTER, Align.CENTER, Align.MIN)))
# only the part of the sleeve that lies inside the hub's own outline can be expected to be solid
exp = (hub_sleeve & (J.REST * (Pos(0, 0, J.HUB_Z - 20) * Cylinder(J.HUB_R, 60, align=(Align.CENTER, Align.CENTER, Align.MIN))))).volume
rows.append(("disc hub, radial (plastic above/below)", round((hub_sleeve & J.parts["disc"]).volume / exp, 3)))
R["insert_walls"] = rows
print("1. INSERT WALLS (share of a 1.6 mm sleeve that is solid; want >= 0.97)")
for n, f in rows: print("   %-42s %.3f %s" % (n, f, "" if f >= 0.97 else "<-- THIN"))

# ---- 2. screw lengths: thread in the insert = length - what it passes through; must be >= 3 and <= hole depth ----
deep = J.INS_L + J.DEEP
scr = [("deck -> posts", 10, p.deck_t - J.CB_L, deep), ("deck -> posts (alt)", 12, p.deck_t - J.CB_L, deep),
       ("deck -> hanger", 10, p.deck_t - J.CB_L, deep), ("deck -> hanger (alt)", 12, p.deck_t - J.CB_L, deep),
       ("crown -> deck", 10, 5.8, J.INS_L + 4.0), ("crown -> deck (alt)", 12, 5.8, J.INS_L + 4.0),
       ("tray -> shell", 10, p.plinth_h - 5.0, deep), ("tray -> shell (alt)", 12, p.plinth_h - 5.0, deep),
       ("chute -> deck", 8, 3.0, J.INS_L + 1.5), ("motor -> hanger", 8, J.PL_T, 4.5)]
R["screws"] = []
print("2. SCREWS (length, passes through, thread engaged, hole depth)")
for n, L, thru, depth in scr:
    eng = L - thru; ok = 3.0 <= eng <= depth
    R["screws"].append((n, L, round(thru, 1), round(eng, 1), depth, ok))
    print("   %-22s M3x%-3d through %.1f  engaged %.1f  hole %.1f  %s" % (n, L, thru, eng, depth, "ok" if ok else "<-- CHECK"))

# ---- 3. tool access: a 5 mm driver, 90 long, straight out from each screw head ----
def driver(x, y, z, up=True, r=2.5, L=90): return cylz(r, L, x, y, z if up else z - L)
acc = []
def test(name, tool, against):
    hit = [(a, round((tool & J.parts[a]).volume, 1)) for a in against if (tool & J.parts[a]).volume > 0.5]
    acc.append((name, hit)); print("   %-34s %s" % (name, "clear" if not hit else "BLOCKED by " + str(hit)))
print("3. TOOL ACCESS")
below = ["motor_mount", "motor", "chute", "sensor_beam", "coupler", "trim_plinth"]
for i, (x, y) in enumerate(J.POSTS): test(f"post screw {i+1} (from top, crown on)", driver(x, y, J.TOP + 0.5), ["trim_crown", "disc", "cone"])
for i, (x, y) in enumerate(J.HANGERS): test(f"hanger screw {i+1} (from top, crown off)", driver(x, y, J.TOP + 0.5), ["disc"])
for i, (x, y) in enumerate(J.CROWN_SCREWS): test(f"crown screw {i+1} (from top)", driver(x, y, J.CROWN_TOP + 0.5), ["disc", "cone", "trim_crown"])
for i, (x, y) in enumerate(J.CHUTE_SCREWS): test(f"chute screw {i+1} (from below, motor hung)", driver(x, y, J.DECK_B - 3.5, up=False, L=70), ["motor_mount", "motor", "chute", "sensor_beam", "coupler"])
for i, (sx, sy) in enumerate([(a, b) for a in (-1, 1) for b in (-1, 1)]):
    t = J.MOT * driver(sx * 15.5, sy * 15.5, J.m_top + J.PL_T + 3.2, L=30, r=1.6)      # 2.5 mm hex key shaft above the screw head
    test(f"motor screw {i+1} (hex key, hanger off deck)", t, ["motor_mount"])
key = J.REST * (Pos(0, J.HUB_R + 0.5, J.SET_Z) * Rot(-90, 0, 0) * Cylinder(1.5, 36, align=(Align.CENTER, Align.CENTER, Align.MIN)))
test("hub set screw (key, crown on, cone off)", key, ["trim_crown", "deck"])
R["access"] = acc

# ---- 4. assembly sweeps: does each step go together along a straight vertical path? ----
print("4. ASSEMBLY SWEEPS (lowered 90 mm in 5 mm steps)")
def sweep(name, moving, fixed, rng=range(5, 95, 5)):
    hits = []
    for dz in rng:
        for m in moving:
            s = Pos(0, 0, dz) * J.parts[m]
            for f in fixed:
                v = (s & J.parts[f]).volume
                if v > 0.5: hits.append((dz, m, f, round(v, 1)))
    print("   %-58s %s" % (name, "clear" if not hits else "HITS " + str(hits[:6])))
    R.setdefault("sweeps", []).append((name, hits))
module = ["deck", "motor_mount", "motor", "coupler", "shaft", "chute", "sensor_beam", "bearing_625"]
sweep("deck module onto the posts, no shell (bench build)", module, ["trim_plinth", "pcb_main", "pcb_pd_trigger"])
sweep("shell (with speaker + eight) over the posts onto the tray", ["shell", "speaker", "diffuser_lemniscate"], ["trim_plinth", "pcb_main", "pcb_pd_trigger"])
sweep("deck module into the shell (final build)", module, ["shell", "speaker", "diffuser_lemniscate", "trim_plinth", "pcb_main"])
sweep("crown down over the disc", ["trim_crown"], ["disc", "deck"], range(2, 40, 2))
sweep("cone down over the hub (crown on)", ["cone"], ["disc", "trim_crown"], range(2, 40, 2))
sweep("disc down onto the rod (crown off)", ["disc"], ["deck", "bearing_625"], range(2, 30, 2))

# ---- 5. overhangs in the stated print orientation (downward faces steeper than 45 deg, off the bed) ----
def stl(path):
    d = open(path, "rb").read(); n = struct.unpack("<I", d[80:84])[0]
    a = np.frombuffer(d, dtype=np.dtype([("n", "<f4", 3), ("v", "<f4", (3, 3)), ("a", "<u2")]), count=n, offset=84)
    return a["v"].astype(float)
ex = math.radians(p.exit_deg)
UP = {"trim_plinth": (0, 0, 1), "shell": (0, 0, 1), "deck": (0, 0, 1), "trim_crown": (0, 0, 1), "disc": (0, 0, 1), "cone": (0, 0, 1),
      "motor_mount": (0, 0, 1), "chute": (-math.sin(ex), math.cos(ex), 0), "test_coupon": (0, 0, 1), "trim_dish": (0, 0, 1)}
print("5. OVERHANGS (area in mm2 of faces pointing down more than 45 deg, above the first layer; by height band)")
R["overhangs"] = {}
for n, up in UP.items():
    v = stl(os.path.join(J.OUT, n + ".stl")); up = np.array(up)
    nrm = np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0]); area = np.linalg.norm(nrm, axis=1) / 2
    nz = (nrm @ up) / np.maximum(np.linalg.norm(nrm, axis=1), 1e-12)
    h = (v @ up); h0 = h.min(); hc = h.mean(axis=1) - h0
    m = (nz < -0.7072) & (hc > 0.3)
    flat = m & (nz < -0.999)
    bands = {}
    for hh, aa, fl in zip(hc[m], area[m], flat[m]):
        k = (round(float(hh), 0), bool(fl)); bands[k] = bands.get(k, 0) + aa
    big = sorted([(k[0], "flat" if k[1] else "sloped", round(a)) for k, a in bands.items() if a > 15], key=lambda t: -t[2])[:7]
    R["overhangs"][n] = dict(total=round(float(area[m].sum())), bands=big)
    print("   %-12s total %5d   %s" % (n, area[m].sum(), big))

# ---- 6. bean gaps ----
rest_overlap = J.EXIT_L / 2 + J.POCKET_L / 2 - math.radians(22.5) * p.pocket_r
R["gaps"] = dict(disc_to_deck=J.FLOAT, disc_to_guard=J.GUARD_GAP, disc_to_crown_radial=0.8, pocket=[J.POCKET_L, J.POCKET_W, p.disc_t + J.FLOAT],
                 rest_overlap_mm=round(rest_overlap, 2), smallest_bean_dia=8.46)
print("6. BEAN GAPS", R["gaps"])
json.dump(R, open(os.path.join(J.OUT, "checks.json"), "w"), indent=1, default=str)
