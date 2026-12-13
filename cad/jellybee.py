"""Jellybee v0.6: parametric model of the jelly bean dispenser base (build123d).

Run:  .venv/bin/python jellybee.py [out_dir]
Writes one STL per part + jellybee_v0_6.step (assembly) + meta.json into out_dir.

All sizes in mm. Jar, tube, beans, motor, coupler, sensors, speaker and LED beads are MEASURED (2026-11-29..12-02).

v0.4 layout (why it differs from v0.3):
- FRAME: the tray (gold plinth) carries 3 tall posts; the deck screws onto the post tops. The motor hangs from the
  deck on its own hanger. So tray + deck + mechanism stand and run with no shell. The shell is a skin: it drops
  over the posts onto the tray (3 screws from below) before the deck module goes in from the top.
- CROWN: the gold jar collar, the seat for the acrylic tube and the guard over the exit are one part, screwed to the
  deck from the top. (v0.3's guard stood on two 2.5 mm legs.)
- CHUTE: a closed duct with straight walls under a slot-shaped exit; it ends inside the shell. A gold spout on the
  tray carries the bean out to the dish.
"""
import math, os, sys, json
from build123d import *

VERSION = "v0.6"
OUT = sys.argv[1] if len(sys.argv) > 1 and __name__ == "__main__" else os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../files/jelly-bean-dispenser/cad/" + VERSION)

# ---------------- PARAMS ----------------
P = dict(
    # glass cloche, MEASURED 2026-11-29: OD ~130, wall ~3, straight inside height 190 to where the dome starts.
    # Wooden base slot: ID 117.3-117.8, OD 131.5-132.3 -> our slot copies it: 117.5 / 132.0.
    jar_od=130.0, jar_wall=3.1, jar_straight=190.0, jar_knob_r=12.0, jar_slot_id=117.5, jar_slot_od=132.0, jar_slot_depth=10.0, collar_h=11.0,
    # clear acrylic tube, holds the beans, rim = max fill. MEASURED: 99.9 OD unsqueezed (flexes to 98.6), wall 2.0
    tube_od=99.9, tube_wall=2.0, tube_h=165.0,
    # Jelly Belly, MEASURED (10 beans): length 14.6-16.0 (mean 15.3), dia 8.46-9.4 (mean 8.9); max used
    bean_l=16.0, bean_w=9.4, bean_t=9.4,
    # hexagonal base
    base_af=180.0, base_h=95.0, wall=3.0,
    plinth_af=196.0, plinth_h=10.0, tray_floor=4.0,
    deck_t=9.0,              # flat underneath (prints with no support); holds the whole 625 bearing + a shoulder
    # metering disc
    disc_d=88.0, disc_t=9.5, pockets=8, pocket_r=34.0,
    exit_deg=-30.0,          # exit angle (front-right face)
    # chute
    chute_slope=35.0, chute_w=22.0,
    # NEMA 17, 17HS16-2004S1 (measured 39.5 body, 42.2 square; boss 22x2; shaft 5x23 with D-flat; M3 holes 31 sq, 4.5 deep)
    motor_w=42.3, motor_h=40.0,
    # lemniscate window on the front face
    lem_a=40.0, lem_ribbon=5.0,
    # fairy-string LED bead (measured 9.3 x 5.5 x 4.5): plain pocket, hot-glued from behind
    led_pocket=(10.5, 6.5, 2.0), lem_leds=15, rim_leds=16,
    # speaker (measured 39.9 OD x 21 deep, front rim ID 36)
    spk_d=39.9, spk_h=21.0,
    guard_h=6.0,
    dish_h=16.0,
)
# ---- fasteners / fits. His rule: +0.1 mm on a hole when something must fit in it. ----
# HARDWARE TO CONFIRM WITH HIM BEFORE PRINTING: the insert's real OD and length (kit B0G8JLX1HR), and the screw lengths.
INS_D = 4.0      # heat-set insert hole. MEASURED 2026-12-03: his inserts are M3 x 4 with a 3.81 mm pilot end, so a 4.0 hole lets the pilot drop in and the knurls bite
INS_L = 4.0      # MEASURED 2026-12-03 (M3 x 4). Holes are deeper than the insert so a screw never bottoms:
DEEP = 4.5       # extra depth where there is plenty of plastic (8.5 total): takes an M3 x 10 or an M3 x 12
M3_CLR = 3.4     # M3 clearance hole
CB_D = 6.2       # counterbore for a 5.5 mm socket head
CB_L = 3.2
FIT = 0.1        # his rule; right for the 16 mm bearing seat (coupon 2026-12-04: perfect)
# Coupon result 2026-12-04: small round holes print about 0.18 mm under size on his H2C at 0.20 mm layers (a 5.10 bore
# measured 4.90-4.94; his rod is 5.04). So a small bore that must SLIDE gets +0.3 over the measured part.
ROD_D = 5.04     # MEASURED rod
ROD_BORE = 5.35  # prints about 5.17: slides on the 5.04 rod, the set screw takes up the rest
WIRE_BORE = 1.95 # 1/16 in (1.59) brass wire, same allowance


def insert_hole(z_face, up=True, extra=1.5):
    """cylinder to subtract for an M3 heat-set insert: opens at z_face, goes up (into material above) or down"""
    d = INS_L + extra
    return Pos(0, 0, z_face if up else z_face - d) * Cylinder(INS_D / 2, d, align=(Align.CENTER, Align.CENTER, Align.MIN))


def cyl(r, h, z=0.0):
    return Pos(0, 0, z) * Cylinder(r, h, align=(Align.CENTER, Align.CENTER, Align.MIN))


def polar(r, deg):
    return (r * math.cos(math.radians(deg)), r * math.sin(math.radians(deg)))


def hexprism(apothem, h, z=0.0):
    return Pos(0, 0, z) * extrude(RegularPolygon(apothem, 6, major_radius=False, rotation=0), h)


def side_profile(pts, half_w):
    """extrude a (radius, z) polygon sideways by +-half_w; the result lies along +X (rotate it to the exit after)"""
    return extrude(Plane.XZ * Polygon(*pts, align=None), amount=half_w, both=True)


# design switches for simulation experiments (defaults = the design as drawn)
LEADIN = os.environ.get("JB_LEADIN", "1") == "1"                 # ramp on each pocket's leading end
GUARD_CHAMFER = os.environ.get("JB_GUARD_CHAMFER", "0") == "1"   # 45 deg chamfer under the guard's leading edge: OFF, it wedged a second bean down into the pocket (sim)
if "JB_DISC_T" in os.environ: P["disc_t"] = float(os.environ["JB_DISC_T"])
p = type("P", (), P)
parts = {}


def keep(name, shape):
    parts[name] = shape
    return shape


H = p.base_h
TOP = H                           # top of the deck = top of the shell
DECK_B = TOP - p.deck_t           # deck underside (86)
apothem = p.base_af / 2
IN_AP = apothem - p.wall          # inside face of the shell walls (87)
ex_ang = math.radians(p.exit_deg)
ux, uy = math.cos(ex_ang), math.sin(ex_ang)
EXIT = Rot(0, 0, p.exit_deg)
TAN = math.tan(math.radians(p.chute_slope))

# where things are, by angle (deg): faces at 30, 90 (USB), 150 (speaker + board), 210, 270 (figure eight), 330 (exit)
POSTS = [polar(92.0, 0), polar(92.0, 120), polar(85.0, 230.7)]        # tray posts -> deck (the third dodges the figure eight)
BOSS_R = IN_AP / math.cos(math.radians(30)) - 5.8                      # shell bosses in 3 corners
BOSSES = [polar(BOSS_R, a) for a in (60, 180, 300)]
HANG_R = 58.5
HANGERS = [polar(HANG_R, a) for a in (15, 105, 195, 285)]              # motor hanger pillars (45 deg off the exit)
CROWN_R = 54.65
CROWN_SCREWS = [polar(CROWN_R, a) for a in (60, 180, 300)]
LED_R = p.tube_od / 2 - p.tube_wall / 2
LED_ANGLES = [10 + 20 * k for k in range(p.rim_leds)] # leave 330 and 350 clear for chute and flange

# ---------------- tray (gold plinth): floor + rim, 3 posts, board standoffs, PD cradle, spout ----------------
# Prints as it stands (flat bottom on the bed, no supports). The shell stands on the rim.
TRAY_F = p.tray_floor
CR_Z = p.plinth_h                 # top of the rim; the PD cradle sits at this height
tray = hexprism(p.plinth_af / 2, p.plinth_h)
tray = fillet(tray.edges().filter_by(Axis.Z), 6)
tray -= hexprism(78.0, p.plinth_h, TRAY_F)                # the well: motor and wiring sit in it
POST_R = 6.5
for x, y in POSTS:
    tray += Pos(x, y, 0) * cyl(POST_R, DECK_B, 0)
_inside = hexprism(IN_AP - 0.5, 60, 0)
for x, y in POSTS:                # flared foot on each post (stiffer, still clear of the shell wall)
    tray += (Pos(x, y, TRAY_F) * Cone(POST_R + 5, POST_R, 22, align=(Align.CENTER, Align.CENTER, Align.MIN))) & _inside
for x, y in POSTS:
    tray -= Pos(x, y, 0) * insert_hole(DECK_B, up=False, extra=DEEP)
for x, y in BOSSES:               # shell screws: M3 x 10 up through the rim, head sunk 5 mm
    tray -= Pos(x, y, 0) * cyl(M3_CLR / 2, p.plinth_h + 2, -1)
    tray -= Pos(x, y, 0) * cyl(CB_D / 2, 5.0 + 1, -1)
# main board: one 70 x 50 perfboard on 4 pinned standoffs, towards the speaker face (150 deg)
BRD = Rot(0, 0, 150)
BRD_Z = TRAY_F + 6.5
for dx in (-23, 23):
    for dy in (-33, 33):
        tray += BRD * Pos(50 + dx, dy, 0) * (cyl(3.5, BRD_Z - TRAY_F + 0.5, TRAY_F - 0.5) + cyl(0.9, 2.2, BRD_Z - 0.1))   # no screws (he has no M2): a 1.8 mm pin locates the board's corner hole, hot glue holds it
keep("pcb_main", BRD * Pos(50, 0, BRD_Z) * (Box(50, 70, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
                                            + Pos(0, 0, 1.6) * Box(44, 62, 12, align=(Align.CENTER, Align.CENTER, Align.MIN))))
# PD trigger board cradle at the back; its USB-C lines up with the opening in the shell
# Same rails and rear stops as print 8. Install board after lowering shell.
PD_Y = IN_AP + 1.70 - 23.02/2
cradle = Pos(0,IN_AP-23.32/2,TRAY_F-.5)*Box(17,23.32,CR_Z+5.4-TRAY_F+.5,align=(Align.CENTER,Align.CENTER,Align.MIN))
cradle -= Pos(0,IN_AP-21.32/2+.5,CR_Z+6)*Box(11.9,22.32,4)
cradle -= Pos(0,IN_AP-11,CR_Z+5)*Box(8,26,6)
tray += cradle
keep("pcb_pd_trigger",Pos(0,PD_Y,CR_Z+4)*(Box(11.5,23.02,1.6,align=(Align.CENTER,Align.CENTER,Align.MIN))
    +Pos(0,11.51-.5-3.65,1.6)*Box(9,7.3,2.65,align=(Align.CENTER,Align.CENTER,Align.MIN))))
# Two open cable guides along the front floor, away from motor and descending shell.
for x in (-30,30):
    for offset in (-5,5):
        tray += Pos(x+offset,-55,TRAY_F+2)*Box(2,8,5)
# ---------------- bean path geometry (radius r along the exit direction, height z) ----------------
# The exit is a slot the shape of a pocket (+2 mm), not a round hole. The chute's throat has the same straight walls.
POCKET_CLR = float(os.environ.get("JB_POCKET_CLR", "0.6"))     # pocket length = longest bean + this. 1.5 let two small beans stand side by side (sim: twice the doubles)
POCKET_L, POCKET_W = p.bean_l + POCKET_CLR, p.bean_w + 1.5          # 17.5 (tangential) x 10.9 (radial)
EXIT_L, EXIT_W = POCKET_L + 2.0, POCKET_W + 2.0             # 19.5 x 12.9
TH_IN, TH_OUT = p.pocket_r - EXIT_W / 2 - 1.05, 42.0         # throat cavity, r 26.5 .. 42
FLOOR_Z0 = DECK_B - 6.0                                      # chute floor starts 6 mm under the deck at the inner wall


def floor_z(r):
    return FLOOR_Z0 - (r - TH_IN) * TAN


def roof_z(r):
    return DECK_B - (r - TH_OUT) * TAN


CH_END = IN_AP - 1.0                                         # the chute stops 1 mm inside the shell wall
WALL_V = 2.0 / math.cos(math.radians(p.chute_slope))         # a 2 mm wall, measured vertically
SP_IN, SP_OUT = apothem + 0.3, p.plinth_af / 2 + 8.0         # spout: from just outside the shell to 8 mm past the plinth


def spout_floor(r):
    return floor_z(r) - 1.0                                  # 1 mm step down from the chute so a bean can't catch


sp_tip = spout_floor(SP_OUT)
spout = side_profile([(SP_IN, CR_Z - 0.5), (p.plinth_af / 2, CR_Z - 0.5), (p.plinth_af / 2, sp_tip - 2 - 8), (SP_OUT, sp_tip - 2),
                      (SP_OUT, sp_tip + 9), (SP_IN, spout_floor(SP_IN) + 9)], p.chute_w / 2 + 2)
spout -= side_profile([(SP_IN - 1, spout_floor(SP_IN - 1)), (SP_OUT + 1, spout_floor(SP_OUT + 1)), (SP_OUT + 1, 80), (SP_IN - 1, 80)], p.chute_w / 2)
tray += EXIT * spout
keep("trim_plinth", tray)

# ---------------- shell: a skin (no structure) ----------------
shell = Pos(0, 0, p.plinth_h) * (extrude(RegularPolygon(apothem, 6, major_radius=False, rotation=0), H - p.plinth_h)
                                 - extrude(RegularPolygon(IN_AP, 6, major_radius=False, rotation=0), H - p.plinth_h))
# front face (normal -Y) lemniscate window: a ribbon cut through the wall, filled by the white eight
lem_pts = []
for i in range(240):
    t = 2 * math.pi * i / 240
    d = 1 + math.sin(t) ** 2
    lem_pts.append((p.lem_a * math.cos(t) / d, p.lem_a * math.sin(t) * math.cos(t) / d))
lem_z = p.plinth_h + (H - p.plinth_h) * 0.48
win = Part()
for x, y in lem_pts[::2]:
    win += Pos(x, -apothem, lem_z + y) * Rot(90, 0, 0) * Cylinder(p.lem_ribbon / 2, 3 * p.wall)
shell = shell - win
lem = win & (Pos(0, -apothem + p.wall / 2, 0) * Box(200, p.wall, 300))
BACK = 5.0     # backing ribbon behind the wall
back = Part()
for x, y in lem_pts[::3]:
    back += Pos(x, -apothem + p.wall + BACK / 2, lem_z + y) * Rot(90, 0, 0) * Cylinder(p.lem_ribbon / 2 + 2.5, BACK)
lem += back
_lx, _ly, _lz = p.led_pocket
# Share one crossing bead. Space the seven remaining beads per loop by arc length.
path=[lem_pts[i%240] for i in range(60,181)]
arc=[0.]
for u,v in zip(path,path[1:]):
    arc.append(arc[-1]+math.dist(u,v))
centres=[60]+[60+min(range(121),key=lambda i:abs(arc[i]-arc[-1]*k/8))+delta for delta in (0,120) for k in range(1,8)]
beads=[]
for i in centres:
    i %= 240
    x,y=lem_pts[i]
    x0,y0=lem_pts[i-1]
    x1,y1=lem_pts[(i+1)%240]
    angle=0 if i==60 else math.degrees(math.atan2(y1-y0,x1-x0))
    loc=Pos(x,-apothem+p.wall+BACK,lem_z+y)*Rot(0,-angle,0)
    lem-=loc*Box(_lx,2*_lz,_ly)
    bead=loc*Box(_lx,4,_ly)
    assert all((bead & other).volume<1e-5 for other in beads)
    beads.append(bead)
keep("diffuser_lemniscate", lem)

# speaker grille (his call 2026-12-02): a hexagon made of little hexagons, on the back-left face (normal 150 deg).
# 37 holes (3 rings round a centre), 4.4 mm across flats on a 5.6 mm pitch (1.2 mm webs): 33.5 x 38.7 mm overall,
# inside the 40 mm speaker. Each hole stands on a point, so its top is a peak and prints with no bridge.
GR_N, GR_PITCH, GR_AF = 3, 5.6, 4.4
grille = Part()
for q in range(-GR_N, GR_N + 1):
    for r in range(-GR_N, GR_N + 1):
        if abs(q + r) > GR_N:
            continue
        gx = GR_PITCH * (q + r / 2)
        gz = lem_z + GR_PITCH * math.sqrt(3) / 2 * r
        grille += Pos(gx, -apothem, gz) * Rot(90, 0, 0) * extrude(RegularPolygon(GR_AF / 2, 6, major_radius=False, rotation=30), 3 * p.wall, both=True)
shell = shell - grille.rotate(Axis.Z, 240)   # front (-90) -> back-left (150)
_spk = Pos(0, -apothem + p.wall + p.spk_h / 2, lem_z) * Rot(90, 0, 0) * Cylinder(p.spk_d / 2, p.spk_h)
# locating rim for the speaker (his ask 2026-12-02), part of the shell: marks where the speaker goes and gives the
# glue something to hold. 4 mm tall, 40.3 bore for the 39.9 speaker. Its outside tapers at 45 deg and the top quarter
# is left open, so it prints on the upright wall with no support (and the speaker can be laid in from above).
RIM_H, RIM_R = 4.0, p.spk_d / 2 + 0.2
_rim = Pos(0, -apothem + p.wall - 0.2, lem_z) * Rot(-90, 0, 0) * (
    Cone(RIM_R + 2.0 + RIM_H + 0.2, RIM_R + 2.0, RIM_H + 0.2, align=(Align.CENTER, Align.CENTER, Align.MIN))
    - Pos(0, 0, -1) * Cylinder(RIM_R, RIM_H + 3, align=(Align.CENTER, Align.CENTER, Align.MIN)))
_rim -= side_profile([(0, lem_z), (-80, lem_z + 80), (80, lem_z + 80)], 200)
shell += _rim.rotate(Axis.Z, 240)
keep("speaker", _spk.rotate(Axis.Z, 240))
# USB-C opening on the back face
shell -= Pos(0, apothem, CR_Z + 4 + 1.6 + 1.6) * Box(12.5, 3 * p.wall + 2, 7.0)
# 1 mm square sill flush with outer face. PCB front is 0.30 mm behind it.
shell += Pos(0,apothem-.5,CR_Z+4.2)*Box(12.5,1,1)
# window for the bean on the exit face: a closed opening, the chute stays inside
WIN_Z0, WIN_Z1 = floor_z(apothem) - 3.0, roof_z(IN_AP) + 1.0
shell -= EXIT * Pos(apothem - p.wall / 2, 0, (WIN_Z0 + WIN_Z1) / 2) * Box(3 * p.wall, p.chute_w + 1.0, WIN_Z1 - WIN_Z0)
# 3 corner bosses at the bottom take the tray screws (inserts from below). They start on the bed: no support.
for x, y in BOSSES:
    b = Pos(x, y, 0) * cyl(5.2, 10.0, p.plinth_h) - Pos(x, y, 0) * insert_hole(p.plinth_h, up=True, extra=DEEP)
    shell += b
keep("shell", shell)

# ---------------- deck: a flat 9 mm plate ----------------
deck = hexprism(IN_AP - 0.3, p.deck_t, DECK_B)
REC = 1.5                                                    # disc recess depth
REC_R = p.disc_d / 2 + 0.8
BRG_TOP = TOP - REC                                          # bearing top = recess floor (93.5)
deck -= cyl(REC_R, REC + 1, TOP - REC)
FLOAT = 1.0                                                  # gap under the disc. Was 0.5: too little once the 5.1 bore's wobble (0.2 at the rim) and print error come off
BRG_Z = BRG_TOP - 5.0 + FLOAT                                # the bearing stands FLOAT proud of the recess floor and carries the disc
deck -= cyl(8.0 + FIT / 2, 5.0 + 0.01, BRG_Z)                # 625 seat: 16.1 bore (his +0.1 rule), light press
deck -= cyl(5.5, 40, DECK_B - 20)                            # rod hole under the bearing: only the outer race sits on the shoulder
deck -= EXIT * Pos(p.pocket_r, 0, DECK_B - 1) * Rot(0, 0, 90) * extrude(SlotCenterToCenter(EXIT_L - EXIT_W, EXIT_W), p.deck_t + 2)
for x, y in POSTS + HANGERS:                                 # M3 x 10 down into the posts and the hanger, heads sunk
    deck -= Pos(x, y, 0) * cyl(M3_CLR / 2, p.deck_t + 2, DECK_B - 1)
    deck -= Pos(x, y, 0) * cyl(CB_D / 2, CB_L + 1, TOP - CB_L)
for x, y in CROWN_SCREWS:                                    # inserts in the top face for the crown
    deck -= Pos(x, y, 0) * insert_hole(TOP, up=False, extra=4.0)   # 8 deep in the 9 mm deck
# 18 fairy-LED locating pockets underneath (10.5 x 6.5, 2 deep) with a 5 mm light hole up to the crown
for a in LED_ANGLES:
    # his call 2026-12-04 (coupon): the pocket only LOCATES the bead. 2 mm deep, 0.5 mm bigger all round; the wires run out
    # flat along the underside and a blob of hot glue over the back holds it. (6 mm deep meant bending the wires hard.)
    deck -= Rot(0, 0, a) * Pos(LED_R, 0, DECK_B - 0.01) * Box(_ly + 0.5, _lx + 0.5, 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
    deck -= Rot(0, 0, a) * Pos(LED_R, 0, 0) * cyl(2.5, p.deck_t + 2, DECK_B - 1)
for i,(x,y) in enumerate(POSTS):
    deck -= Pos(x,y,0)*cyl(4.3,1.5,TOP-1.2)
    keep(f"deck_cap_{i+1}",Pos(x,y,0)*(cyl(4.1,2.0,TOP-1.2)-cyl(3.15,1.5,TOP-1.5)))
keep("deck", deck)

# ---------------- metering disc ----------------
# Turns CLOCKWISE seen from above, so a pocket reaches the exit from its +angle side.
DISC_Z = BRG_TOP + FLOAT        # the disc floats above the recess floor, sitting on the bearing's inner race (pocket depth = disc 9.5 + 1.0)
disc = cyl(p.disc_d / 2, p.disc_t, DISC_Z)
for k in range(p.pockets):
    a = 360.0 * k / p.pockets
    disc -= Rot(0, 0, a) * Pos(p.pocket_r, 0, DISC_Z - 1) * Rot(0, 0, 90) * extrude(SlotCenterToCenter(POCKET_L - POCKET_W, POCKET_W), p.disc_t + 2)
    # lead-in (his call): the pocket's LEADING end (the end that meets a bean first) ramps down 3 mm at 45 deg.
    # It follows the pocket's own rounded outline, so nothing is cut outside the pocket's width.
    zt = DISC_Z + p.disc_t
    lo = Rot(0, 0, a) * Pos(p.pocket_r, 0, zt - 3.0) * Rot(0, 0, 90) * SlotCenterToCenter(POCKET_L - POCKET_W, POCKET_W)
    hi = Rot(0, 0, a) * Pos(p.pocket_r, -1.5, zt + 0.01) * Rot(0, 0, 90) * SlotCenterToCenter(POCKET_L - POCKET_W + 3.0, POCKET_W)
    if LEADIN:
        disc -= loft([lo.face(), hi.face()])
# set-screw hub on top
disc -= cyl(9.0, 0.4, DISC_Z - 0.01) - cyl(4.2, 1, DISC_Z - 0.5)   # relief ring: the flat underside touches only the inner race (prints flat on the bed)
HUB_Z, HUB_H, HUB_R = DISC_Z + p.disc_t, 14.0, 7.0   # 14 tall: 3.5 mm of plastic above the radial insert (12 left only 1.5)
SET_Z = HUB_Z + 8.5             # the set screw sits above the crown's inner wall, so a hex key reaches it with the crown on
disc += Pos(0, 0, HUB_Z) * (Cylinder(HUB_R, HUB_H, align=(Align.CENTER, Align.CENTER, Align.MIN)) - Pos(HUB_R + 5.0, 0, 0) * Box(12, 20, 40))   # flat at x = 5 keys the cone
disc -= cyl(ROD_BORE / 2, p.disc_t + HUB_H + 3, DISC_Z - 1.5)       # 5.35 bore for the 5.04 rod (see ROD_BORE)
disc -= Pos(0, 2.0, SET_Z) * Rot(-90, 0, 0) * Cylinder(INS_D / 2, HUB_R, align=(Align.CENTER, Align.CENTER, Align.MIN))   # radial insert
# REST position: the exit sits midway between two pockets (each overlaps the slot by only ~5 mm, too small for a bean).
# Firmware: after the beam sees the last bean, turn on 22.5 deg and stop there.
REST = Rot(0, 0, p.exit_deg + 22.5)
keep("disc", REST * disc)

# ---------------- cone: carries the pile, stirs it ----------------
cone_z = HUB_Z
GUARD_GAP = 1.0
GUARD_Z = DISC_Z + p.disc_t + GUARD_GAP                     # underside of the guard, 1.0 above the disc (was 0.8)
GUARD_TOP = GUARD_Z + p.guard_h
cone = Pos(0, 0, cone_z) * Cone(23, 4, 34, align=(Align.CENTER, Align.CENTER, Align.MIN))
# v0.5, from his first test with real beans (2026-12-05): the three sweep arms are GONE. A bean jammed between an arm
# and the edge of the guard; with the arms broken off it ran much better. The 4 ribs stay but are triangles
# (7 wide, 2 proud, about 30 deg faces) so a bean rides up and over a rib; a square rib could catch one.
ARMS = os.environ.get("JB_ARMS", "0") == "1"
_rib = extrude(Polygon((-1.0, -3.5), (-1.0, 3.5), (2.0, 0.0), align=None), amount=18, both=True)
cone_plain = cone                                        # the same cone with no ribs at all: a spare to try if a rib ever nips a bean
for k in range(4):
    cone += Rot(0, 0, 90 * k + 22.5) * Pos(13.5 + 0.8, 0, cone_z + 17) * Rot(0, -math.degrees(math.atan2(19, 34)), 0) * _rib
cone = cone & cyl(60, 34.0, cone_z)                      # trim the ribs flush with the cone's base and top
ARM_Z = GUARD_TOP + 1.5
if ARMS:
    for k in range(3):
        cone += Rot(0, 0, 120 * k) * Pos(0, 0, ARM_Z) * Rot(0, 0, -20) * Pos(16 + 13, 0, 0) * Box(26, 3, 3, align=(Align.CENTER, Align.CENTER, Align.MIN))
cone -= Pos(0, 0, cone_z - 0.01) * (Cylinder(HUB_R + 0.2, HUB_H + 0.4, align=(Align.CENTER, Align.CENTER, Align.MIN)) - Pos(HUB_R + 5.2, 0, 0) * Box(12, 20, 40))
cone -= Pos(0, 0, cone_z + HUB_H + 0.39) * Cone(HUB_R + 0.2, 0.85, 6.6, align=(Align.CENTER, Align.CENTER, Align.MIN)) - Pos(HUB_R + 5.2, 0, cone_z) * Box(12, 20, 40)   # pointed roof over the hub bore: no flat ceiling to bridge
cone -= cyl(WIRE_BORE / 2, 16, cone_z + 34 - 15)                     # 1/16 in brass wire, glued
cone_plain -= Pos(0, 0, cone_z - 0.01) * (Cylinder(HUB_R + 0.2, HUB_H + 0.4, align=(Align.CENTER, Align.CENTER, Align.MIN)) - Pos(HUB_R + 5.2, 0, 0) * Box(12, 20, 40))
cone_plain -= Pos(0, 0, cone_z + HUB_H + 0.39) * Cone(HUB_R + 0.2, 0.85, 6.6, align=(Align.CENTER, Align.CENTER, Align.MIN)) - Pos(HUB_R + 5.2, 0, cone_z) * Box(12, 20, 40)   # pointed roof over the hub bore: no flat ceiling to bridge
cone_plain -= cyl(WIRE_BORE / 2, 16, cone_z + 34 - 15)                     # 1/16 in brass wire, glued
# Clearance over a standard M3x6 socket head as cone slides down
relief=Pos(0,8.75,cone_z+5.9)*Box(6.6,7.5,12.2)
cone-=relief
cone_plain-=relief
keep("cone", REST * cone)

# ---------------- crown: jar collar + tube seat + guard, one gold part ----------------
JB = TOP + p.collar_h - p.jar_slot_depth                    # the jar rim sits here (1 mm above the deck)
CROWN_TOP = GUARD_TOP                                       # inner land: level with the top of the guard
TUBE_Z = CROWN_TOP - 3.0                                    # the tube stands in a 3 mm groove
SLOT_IN, SLOT_OUT = p.jar_slot_id / 2, p.jar_slot_od / 2
crown = cyl(SLOT_OUT + 9, p.collar_h, TOP) - cyl(REC_R, p.collar_h + 1, TOP - 0.5)           # outer collar ring
crown += cyl(SLOT_IN, CROWN_TOP - TOP, TOP) - cyl(REC_R, CROWN_TOP - TOP + 1, TOP - 0.5)     # inner land, taller
crown -= cyl(SLOT_OUT, 40, JB) - cyl(SLOT_IN, 40, JB)                                         # jar slot
crown -= cyl(p.tube_od / 2 + 0.6, 10, TUBE_Z) - cyl(p.tube_od / 2 - p.tube_wall - 0.6, 10, TUBE_Z)   # tube groove
# funnel the top of the inner wall so no bean can sit on it
crown -= Pos(0, 0, CROWN_TOP - 2.0) * (Cone(REC_R, REC_R + 2.0, 2.01, align=(Align.CENTER, Align.CENTER, Align.MIN)))
# guard: a sector over the exit, part of the crown. Its root runs under the tube into the body of the crown.
# How wide: a pocket (+-14.7 deg) must be fully covered before its leading end reaches the exit slot (+-16.4 deg), and
# stay covered until its trailing end has left the slot. Otherwise the pile pours through the pocket into the exit
# (the v0.3 guard, +-24 deg, did exactly that in simulation: two beans from half the pockets). So: >= 46 deg each side.
G_HALF = math.radians(float(os.environ.get("JB_GUARD_HALF", "50")))
G_IN = p.pocket_r - POCKET_W / 2 - 1.5                      # 27.05: covers the pockets, clear of the cone's ribs
G_OUT = REC_R + 1.7                                         # 46.5: inside the tube (ID 95.9) above the crown's wall
wedge = extrude(Polygon((0, 0), (80 * math.cos(ex_ang - G_HALF), 80 * math.sin(ex_ang - G_HALF)),
                        (80 * math.cos(ex_ang + G_HALF), 80 * math.sin(ex_ang + G_HALF)), align=None), 400)
# v0.5 (his idea 2026-12-05): the guard's top is a ramp up from each end to a peak over the exit, so beans roll off it
# and nothing can be pinched against a square end. Flat underside as before. Ends 1.5 mm thick, peak 17 mm.
G_NOSE, G_PEAK = 1.5, 17.0
RAMP = os.environ.get("JB_RAMP", "1") == "1"
if RAMP:
    secs = []
    n = 20
    for i_ in range(n + 1):
        th = ex_ang - G_HALF + 2 * G_HALF * i_ / n
        h = G_NOSE + (G_PEAK - G_NOSE) * (1 - abs(2.0 * i_ / n - 1))
        pl = Plane(origin=(0, 0, 0), x_dir=(math.cos(th), math.sin(th), 0), z_dir=(-math.sin(th), math.cos(th), 0))   # local y = -Z
        secs.append((pl * Polygon((5.0, -GUARD_Z), (G_OUT + 2, -GUARD_Z), (G_OUT + 2, -(GUARD_Z + h)), (5.0, -(GUARD_Z + h)), align=None)).face())
    # Inner face: a plain cylinder at G_IN. (Tried 2026-12-05: an inner face that follows the cone 4 mm off, to leave no
    # trench. In simulation the ribs then scissored beans against the ramp's inner edge about 30 times a run, against 0-1
    # with this plain face, so it was dropped. JB_WRAP=1 rebuilds that variant.)
    if os.environ.get("JB_WRAP", "0") == "1":
        guard = loft(secs, ruled=True) & (cyl(G_OUT, 60, GUARD_Z - 1) - Pos(0, 0, cone_z) * Cone(23 + 4.0, 4 + 4.0, 34, align=(Align.CENTER, Align.CENTER, Align.MIN)) - cyl(8.0, 40, cone_z + 33))
    else:
        guard = loft(secs, ruled=True) & (cyl(G_OUT, 60, GUARD_Z - 1) - cyl(G_IN, 62, GUARD_Z - 2))
else:
    guard = (cyl(REC_R + 1.0, p.guard_h, GUARD_Z) - cyl(p.pocket_r - POCKET_W / 2 - 3.2, p.guard_h + 1, GUARD_Z - 0.5)) & wedge
crown += guard
for a in LED_ANGLES:                                        # light holes from the deck's LEDs up to the tube's edge
    crown -= Rot(0, 0, a) * Pos(LED_R, 0, 0) * cyl(2.5, TUBE_Z - TOP + 2, TOP - 1)
for x, y in CROWN_SCREWS:                                   # 3 x M3 x 10 from the top, heads sunk deep
    crown -= Pos(x, y, 0) * cyl(M3_CLR / 2, 40, TOP - 1)
    crown -= Pos(x, y, 0) * cyl(CB_D / 2, 40, TOP + 5.8)
for i,(x,y) in enumerate(CROWN_SCREWS):
    keep(f"gold_cap_{i+1}",Pos(x,y,0)*cyl(2.92,3,CROWN_TOP-3))
keep("trim_crown", crown)

# ---------------- chute: closed duct, straight walls, single flange ----------------
HW = p.chute_w / 2
ch_out = side_profile([(TH_IN - 2, DECK_B), (TH_IN - 2, FLOOR_Z0 - WALL_V - 1.4), (CH_END, floor_z(CH_END) - WALL_V),
                       (CH_END, roof_z(CH_END) + WALL_V), (TH_OUT + WALL_V / TAN, DECK_B)], HW + 2)
ch_in = side_profile([(TH_IN, DECK_B + 1), (TH_IN, FLOOR_Z0), (CH_END + 1, floor_z(CH_END + 1)),
                      (CH_END + 1, roof_z(CH_END + 1)), (TH_OUT, DECK_B), (TH_OUT, DECK_B + 1)], HW)
chute = ch_out - ch_in
# one flange on the +side only (so the chute prints on its other side with nothing hanging): 2 x M3 x 8 up into the deck
# positions set by two checks: >= 1.6 mm of plastic between each insert and the LED pockets (r 46+), and a straight
# path for the driver past the hanger arm
CHUTE_SCREWS_L = [(31.0, HW + 2 + 3.5), (38.5, HW + 2 + 3.5)]
fl = Pos((TH_IN - 2 + 45.5) / 2, HW + 2 + 4.5 - 0.5, DECK_B - 3) * Box(45.5 - TH_IN + 2, 10.0, 3.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
for r_, l_ in CHUTE_SCREWS_L:
    fl -= Pos(r_, l_, 0) * cyl(M3_CLR / 2, 6, DECK_B - 4)
chute += fl
chute = EXIT * chute
CHUTE_SCREWS = [(r_ * ux - l_ * uy, r_ * uy + l_ * ux) for r_, l_ in CHUTE_SCREWS_L]
for x, y in CHUTE_SCREWS:
    parts["deck"] = parts["deck"] - Pos(x, y, 0) * insert_hole(DECK_B, up=True, extra=1.5)
# break-beam pair across the duct. Treedix modules MEASURED: 10.1 x 20 x 8.05 housing, 13.77 incl. the 5 mm LED dome
BB_R = 64.0
# Beam height. First bench run with beans (2026-12-08): beans fell but the beam counted none. The hole was at mid-height
# (6.9 mm above the floor, lens 4.4-9.4), and a bean lying on the floor is only 8.5-9.4 thick, so light passed over it.
# Now 4.0 mm above the floor (lens 1.5-6.5): any bean on the floor covers it.
BEAM_UP = 4.0
BB_Z = floor_z(BB_R) + BEAM_UP / math.cos(math.radians(p.chute_slope))
_mod = Pos(0, HW + 5.7 + 8.05 / 2, 0) * Box(10.1, 8.05, 20) + Pos(0, HW + 5.7 / 2, 0) * Rot(90, 0, 0) * Cylinder(2.5, 5.7)
bb = EXIT * Pos(BB_R, 0, BB_Z)
keep("sensor_beam", bb * (_mod + Rot(0, 0, 180) * _mod))
chute -= bb * Rot(90, 0, 0) * Cylinder(2.5 + 0.3, p.chute_w + 10)
keep("chute", chute)
c0 = Vector(p.pocket_r * ux, p.pocket_r * uy, floor_z(p.pocket_r))

# honey-pot dish under the spout
dish_r = p.plinth_af / 2 + 4 + 34
dish_c = Vector(dish_r * ux, dish_r * uy, 0)
dish = Pos(dish_c) * (cyl(34, p.dish_h) - cyl(30, 30, 4))
dish = fillet(dish.edges().group_by(Axis.Z)[-1], 1.5)
keep("trim_dish", dish)

# ---------------- drive stack ----------------
# z: motor 8..48 hangs under the hanger plate 48..52 | coupler 58.5..83.5 (12.5 mm of motor shaft, 12 mm of rod) |
# deck 86..95 | 625 bearing 89..94 on a 3 mm shoulder | disc 94..104 (sits on the inner race) |
# hub 104..116, set screw at 112.5 | rod 71.5..115.5 = cut one 100 mm rod to 44 mm.
m_top = 48.0
MOT = Rot(0, 0, p.exit_deg)       # motor square turned so its diagonals point at the hanger pillars (15, 105, ...)
keep("motor", MOT * (Pos(0, 0, m_top - p.motor_h) * Box(p.motor_w, p.motor_w, p.motor_h, align=(Align.CENTER, Align.CENTER, Align.MIN))
                     + cyl(11, 2, m_top) + cyl(2.5, 23, m_top)))
keep("coupler", cyl(7.0, 25.0, m_top + 10.5))
ROD_Z0, ROD_L = m_top + 23.5, 44.0
keep("shaft", cyl(2.5, ROD_L, ROD_Z0))
keep("bearing_625", cyl(8, 5, BRG_Z) - cyl(2.5, 6, BRG_Z - 0.5))
# motor hanger: a plate on the motor's face (4 x M3 x 8 into the motor) with 4 pillars UP to the deck.
# Prints plate-down with no supports. Deck screws (M3 x 10, from the top, under the crown) go into inserts in the pillar tops.
PL_T = 4.0
hang = Pos(0, 0, m_top) * Box(46, 46, PL_T, align=(Align.CENTER, Align.CENTER, Align.MIN))
for k in range(4):
    hang += Rot(0, 0, 45 + 90 * k) * Pos(HANG_R / 2, 0, m_top) * Box(HANG_R, 13, PL_T, align=(Align.CENTER, Align.CENTER, Align.MIN))
    hang += Rot(0, 0, 45 + 90 * k) * Pos(HANG_R, 0, 0) * cyl(6.5, PL_T, m_top)
hang -= cyl(11.0 + 0.3, PL_T + 2, m_top - 1)                 # 22 mm boss
for sx in (-1, 1):
    for sy in (-1, 1):
        hang -= Pos(sx * 15.5, sy * 15.5, 0) * cyl(M3_CLR / 2, PL_T + 2, m_top - 1)
for k in range(4):
    hang += Rot(0, 0, 45 + 90 * k) * Pos(HANG_R, 0, 0) * (cyl(5.5, DECK_B - m_top, m_top))
# a gusset on each arm, from just outside the motor screw head up into the pillar: makes the arms about 30x stiffer
# (first resonance of the motor on bare 4 mm arms would be near 110 Hz, in a stepper's range). Prints with no support.
for k in range(4):
    hang += Rot(0, 0, 45 + 90 * k) * side_profile([(27.0, m_top + PL_T - 0.1), (HANG_R - 3.0, m_top + PL_T - 0.1), (HANG_R - 3.0, m_top + PL_T + 22.0)], 1.75)
hang = MOT * hang
for x, y in HANGERS:
    hang -= Pos(x, y, 0) * insert_hole(DECK_B, up=False, extra=DEEP)
keep("motor_mount", hang)

# ---------------- glass ----------------
t_in = p.tube_od / 2 - p.tube_wall
keep("glass_tube", cyl(p.tube_od / 2, p.tube_h, TUBE_Z) - cyl(t_in, p.tube_h + 2, TUBE_Z - 1))
jr = p.jar_od / 2
straight = p.jar_straight
jar_o = Pos(0, 0, JB) * (Cylinder(jr, straight, align=(Align.CENTER, Align.CENTER, Align.MIN)) + Pos(0, 0, straight) * Sphere(jr))
jar_i = Pos(0, 0, JB - 0.5) * (Cylinder(jr - p.jar_wall, straight, align=(Align.CENTER, Align.CENTER, Align.MIN)) + Pos(0, 0, straight) * Sphere(jr - p.jar_wall))
jar = (jar_o - jar_i) & Pos(0, 0, JB) * Box(400, 400, 400, align=(Align.CENTER, Align.CENTER, Align.MIN))
jar += Pos(0, 0, JB + straight + jr + p.jar_knob_r - 3) * Sphere(p.jar_knob_r)
keep("glass_jar", jar)

# ---------------- bee on a brass wire (fill mark) ----------------
fill_z = TUBE_Z + p.tube_h
wire_top = fill_z + 16
keep("trim_wire", cyl(0.8, wire_top + 6 - cone_z - 24, cone_z + 24))
BZ = wire_top + 8
bee = Pos(0, 0, BZ) * scale(Sphere(8), (1.5, 1, 1))
head = Pos(-13, 0, BZ + 1) * Sphere(5.5)

stripes=((Pos(0, 0, BZ) * ((Pos(-3, 0, 0) * Rot(0, 90, 0) * Cylinder(8.3, 2.6)) + (Pos(3.5, 0, 0) * Rot(0, 90, 0) * Cylinder(7.9, 2.6))
                     + (Pos(9, 0, 0) * Rot(0, 90, 0) * Cylinder(6.0, 2.2))) & Pos(0, 0, BZ) * scale(Sphere(8.4), (1.5, 1.05, 1.05))) + head)
wing = scale(Sphere(7), (1.0, 0.55, 0.12))
wings=(Pos(1, 0, BZ + 8) * (Pos(0, 6, 0) * Rot(25, 0, 15) * wing + Pos(0, -6, 0) * Rot(-25, 0, -15) * wing))

socket=cyl(WIRE_BORE/2,9,wire_top-2)
keep("bee_body",bee-stripes-wings-socket)
keep("bee_stripes",stripes-wings-socket)
keep("bee_wings",wings)

# ---------------- fit-test coupon (print this first; not part of the assembly) ----------------
# One small block with every fit that matters, so a 20-minute print answers the tolerance questions before a long one.
coupon = Box(74, 30, 9.5, align=(Align.MIN, Align.CENTER, Align.MIN))
coupon -= Pos(12, 0, 4.5) * cyl(8.0 + FIT / 2, 6) + Pos(12, 0, -1) * cyl(5.5, 12)                 # 625 seat 16.1, on its shoulder
coupon -= Pos(27, 7, -1) * cyl(ROD_BORE / 2, 12)                                                  # 5.1 bore for the rod
coupon -= Pos(27, -7, 9.5 - INS_L - 1.5) * cyl(INS_D / 2, 10)                                      # insert hole 4.0 x 6.5
coupon -= Pos(37, 7, -1) * cyl(M3_CLR / 2, 12) + Pos(37, 7, 9.5 - CB_L) * cyl(CB_D / 2, 5)         # M3 clearance + counterbore
coupon -= Pos(37, -7, -1) * cyl(2.8, 12)                                                           # 5.6 hole for the break-beam dome
coupon -= Pos(52, 0, -1) * Rot(0, 0, 90) * extrude(SlotCenterToCenter(POCKET_L - POCKET_W, POCKET_W), 12)   # one bean pocket
coupon -= Pos(66, 0, -0.01) * Box(_ly, _lx, 6.0, align=(Align.CENTER, Align.CENTER, Align.MIN)) + Pos(66, 0, -1) * cyl(2.5, 12)   # LED pocket (from below) + light hole
# saddle for each break-beam module (print 2), replacing the plain spacer ring (his ask 2026-12-04: the ring left the
# module hanging on a blob of hot glue). MEASURED: LED 5.0 across, 5.7 proud, with an 8 x 0.75 collar; housing 10.1 wide
# x 20 long x 8.05 deep. FROM HIS PHOTO (not calipers, +-0.5): the LED is about 5 mm from one end of the housing.
# The saddle glues flat to the chute's side wall; the module's whole face sits on it between two fences, the collar in
# a shallow recess, so the LED's tip ends flush with the inside of the 2 mm wall. Open at both ends, so the LED's
# exact position along the housing does not matter.
SAD_T = 5.7 - 2.0                     # collar seat + housing seat: the housing's face is 0.75 behind the collar's
saddle = Pos(5.0, 0, 0) * Box(24.0, 14.5, SAD_T, align=(Align.CENTER, Align.CENTER, Align.MIN))             # LED hole 7 mm from one end
for sy in (-1, 1):
    saddle += Pos(5.0, sy * (10.1 / 2 + 0.2 + 1.0), SAD_T) * Box(24.0, 2.0, 4.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
saddle -= cyl(2.8, SAD_T + 2, -1)                                    # 5.6 hole (coupon: fits)
# peg for the module's own mounting hole (his idea 2026-12-04). FROM HIS PHOTOS, not calipers: the hole is about 3.2 mm,
# about 10 mm from the LED's centre. The peg is 2.4 mm so it still goes in if that is half a millimetre out.
saddle += Pos(10.0, 0, SAD_T - 0.1) * Cylinder(1.2, 5.1, align=(Align.CENTER, Align.CENTER, Align.MIN))
saddle -= cyl(4.3, 0.8 + 0.01, SAD_T - 0.8)                          # recess for the 8 x 0.75 collar
# rod-bore test: three bores for the 5.04 rod, 5.25 / 5.35 / 5.45, smallest at the notched end
bore_test = Box(36, 12, 8, align=(Align.MIN, Align.CENTER, Align.MIN)) - Pos(0, 0, -1) * Box(2, 4, 12, align=(Align.CENTER, Align.CENTER, Align.MIN))
for k, d in enumerate((5.25, 5.35, 5.45)):
    bore_test -= Pos(8 + 10 * k, 0, -1) * cyl(d / 2, 12)
EXTRA = {"test_coupon": coupon, "sensor_saddle": saddle, "rod_bore_test": bore_test, "cone_smooth": REST * cone_plain}

# pairs that touch or nest on purpose (a fit, not a clash)
SKIP = {frozenset(x) for x in [
    ("shaft", "disc"), ("shaft", "coupler"), ("shaft", "bearing_625"), ("bearing_625", "deck"), ("coupler", "motor"), ("shaft", "motor"),
    ("motor_mount", "motor"), ("pcb_main", "trim_plinth"), ("pcb_pd_trigger", "trim_plinth"), ("shaft", "cone"), ("bearing_625", "disc"),
    ("diffuser_lemniscate", "shell"), ("cone", "disc"), ("trim_wire", "cone"), ("bee_body", "bee_stripes"), ("bee_body", "bee_wings"),
    ("bee_stripes", "bee_wings"), ("trim_wire", "bee_body"), ("speaker_ring", "speaker"), ("speaker_ring", "shell"), ("speaker", "shell"),
    ("sensor_beam", "chute")]}
ROTATING = ["disc", "cone", "shaft", "coupler", "trim_wire", "bee_body", "bee_stripes", "bee_wings"]


def clash_check(vol_min=0.5):
    names = list(parts)
    out = []
    for i, a in enumerate(names):
        for b in names[i + 1:]:
            if frozenset((a, b)) in SKIP:
                continue
            ba, bb_ = parts[a].bounding_box(), parts[b].bounding_box()
            if ba.min.X > bb_.max.X or bb_.min.X > ba.max.X or ba.min.Y > bb_.max.Y or bb_.min.Y > ba.max.Y or ba.min.Z > bb_.max.Z or bb_.min.Z > ba.max.Z:
                continue
            v = (parts[a] & parts[b]).volume
            if v > vol_min:
                out.append((a, b, round(v, 1)))
    return out


def main():
    os.makedirs(OUT, exist_ok=True)
    clashes = clash_check()
    print("CLASHES:", clashes if clashes else "none")
    solids = {n: len(s.solids()) for n, s in parts.items()}
    print("SOLIDS (should be 1 each):", {n: c for n, c in solids.items() if c != 1} or "all single")
    for n, s in parts.items():
        export_stl(s, os.path.join(OUT, f"{n}.stl"), tolerance=0.05, angular_tolerance=0.2)
        if n=="bee_wings": s.color=Color(1.,1.,1.)
        s.label = n
        s.color=Color("gold" if n.startswith(("trim","gold")) else "yellow" if n=="bee_body" else "white" if n.startswith(("bee_wings","diffuser")) else "orange" if n in ("disc","cone") else "darkgreen" if n.startswith("pcb") else "dimgray" if n=="shell" else "black" if n.startswith(("deck","bee_stripes","chute")) else "silver")
        if n.startswith("glass"): s.color=Color(.8,.95,1,.22)
    for n, s_ in EXTRA.items():
        export_stl(s_, os.path.join(OUT, f"{n}.stl"), tolerance=0.05, angular_tolerance=0.2)
    export_step(Compound(label="jellybee_" + VERSION.replace(".", "_"), children=list(parts.values())),
                os.path.join(OUT, "jellybee_" + VERSION.replace(".", "_") + ".step"))
    # Preserve white on multipart wings in STEP readers that drop the initial compound style.
    step_path=os.path.join(OUT,"jellybee_"+VERSION.replace(".","_")+".step")
    restored=import_step(step_path)
    for child in restored.children:
        if child.label in ("bee_wings","diffuser_lemniscate"):
            child.color=Color(1.,1.,1.)
    export_step(restored,step_path)
    vols = {n: round(s.volume / 1000, 1) for n, s in parts.items()}
    meta = dict(version=VERSION, params=P, fill_z=fill_z, top=TOP, beans_r=t_in, cone_z=cone_z, dish=[dish_c.X, dish_c.Y], exit=[c0.X, c0.Y],
                clashes=clashes, solids=solids, volume_cm3=vols, tube_z=TUBE_Z, guard_z=GUARD_Z, guard_half_deg=math.degrees(G_HALF), pocket=[POCKET_L, POCKET_W], leadin=LEADIN, guard_chamfer=GUARD_CHAMFER, arms=ARMS, ramp=RAMP, disc_z=DISC_Z, rod_len=ROD_L,
                tube_capacity_ml=round(math.pi * t_in ** 2 * (p.tube_h - 3) / 1000))
    json.dump(meta, open(os.path.join(OUT, "meta.json"), "w"), indent=1)
    print(json.dumps({k: v for k, v in meta.items() if k != "params"}, indent=1))


if __name__ == "__main__":
    main()
