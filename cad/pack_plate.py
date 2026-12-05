"""Pack parts onto one bed and write a single 3MF.  .venv/bin/python pack_plate.py
Footprints are the true outlines (projected from the meshes), so parts nest by shape, not by bounding box.
Bed: Bambu H2C, kept inside 300 x 315 mm (clear of the left-nozzle-only strip), 4 mm between parts."""
import os, math, struct, itertools, random
import numpy as np
from shapely.geometry import Polygon, box
from shapely.ops import unary_union
from shapely import affinity
import jellybee as J
from build123d import Mesher, Pos, Rot, Unit

BED_W, BED_D, GAP = 300.0, 315.0, 4.0

def footprint(shape):
    v, tris = shape.tessellate(0.3, 0.5)
    pts = np.array([(p.X, p.Y) for p in v])
    polys = []
    for a, b, c in tris:
        t = Polygon([pts[a], pts[b], pts[c]])
        if t.area > 1e-6: polys.append(t)
    return unary_union(polys).buffer(0.01).simplify(0.2)

def laid(name):
    s = J.parts[name]
    if name == "chute": s = Rot(90, 0, 0) * Rot(0, 0, -J.p.exit_deg) * s        # on its side, flange up
    b = s.bounding_box()
    return Pos(-(b.min.X + b.max.X) / 2, -(b.min.Y + b.max.Y) / 2, -b.min.Z) * s

names = ["deck", "trim_crown", "motor_mount", "disc", "cone", "chute"]
shapes = {n: laid(n) for n in names}
fp = {n: footprint(shapes[n]) for n in names}
fp["trim_crown"] = Polygon(fp["trim_crown"].exterior)       # do not nest anything inside the crown (its guard needs supports there)
ROTS = {"deck": [0, 30], "trim_crown": [0], "motor_mount": [0, 15, 30, 45, 60, 75], "disc": [0], "cone": [0, 30, 60, 90], "chute": [0, 30, 60, 90, 120, 150]}
bed = box(0, 0, BED_W, BED_D)

def try_order(order, rots, step=4.0):
    placed, out = [], {}
    for n in order:
        g0 = affinity.rotate(fp[n], rots[n], origin=(0, 0))
        minx, miny, maxx, maxy = g0.bounds
        done = False
        y = -miny
        while y + maxy <= BED_D and not done:
            x = -minx
            while x + maxx <= BED_W:
                g = affinity.translate(g0, x, y)
                gb = g.buffer(GAP / 2)
                if all(not gb.intersects(q) for q in placed):
                    placed.append(gb); out[n] = (x, y, rots[n]); done = True; break
                x += step
            y += step
        if not done: return None
    return out

best = None
random.seed(3)
orders = [o for o in itertools.permutations(names) if o[0] in ("deck", "trim_crown") and o[1] in ("deck", "trim_crown", "motor_mount")]
for order in orders:
    for _ in range(12):
        rots = {n: random.choice(ROTS[n]) for n in names}
        r = try_order(order, rots)
        if r:
            ys = max(affinity.translate(affinity.rotate(fp[n], a, origin=(0, 0)), x, y).bounds[3] for n, (x, y, a) in r.items())
            if best is None or ys < best[0]: best = (ys, r)
    if best and best[0] < BED_D - 15: break
assert best, "no layout found"
print("layout height used: %.0f of %.0f" % (best[0], BED_D))
m = Mesher(unit=Unit.MM)
polys = []
for n, (x, y, a) in best[1].items():
    s = Pos(x - BED_W / 2, y - BED_D / 2, 0) * Rot(0, 0, a) * shapes[n]
    s.label = n
    m.add_shape(s, part_number=n, linear_deflection=0.02, angular_deflection=0.2)
    g = affinity.translate(affinity.rotate(fp[n], a, origin=(0, 0)), x, y); polys.append((n, g))
    print("  %-12s at %.0f, %.0f  turned %d deg   bounds %s" % (n, x, y, a, [round(v) for v in g.bounds]))
# verify: inside the bed and no two parts closer than the gap
ok = all(bed.contains(g) for _, g in polys)
dmin = min(a.distance(b) for (_, a), (_, b) in itertools.combinations(polys, 2))
print("inside bed:", ok, " smallest gap between parts: %.1f mm" % dmin)
path = os.path.join(J.OUT, "print-3-mechanism-one-plate.3mf")
m.write(path); print("wrote", path)
# picture of the layout
import json
svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="640" height="672" viewBox="-10 -10 320 336"><rect x="-10" y="-10" width="320" height="336" fill="#fbf8f1"/><rect x="0" y="0" width="300" height="315" fill="#3a3a3a"/>']
for n, g in polys:
    geoms = [g] if g.geom_type == "Polygon" else list(g.geoms)
    for q in geoms:
        d = "M " + " L ".join("%.1f,%.1f" % (px, BED_D - py) for px, py in q.exterior.coords) + " Z"
        for h in q.interiors: d += " M " + " L ".join("%.1f,%.1f" % (px, BED_D - py) for px, py in h.coords) + " Z"
        svg.append('<path d="%s" fill="#f2731c" fill-rule="evenodd" stroke="#7a3a08" stroke-width="0.6"/>' % d)
    c = g.representative_point(); svg.append('<text x="%.0f" y="%.0f" font-size="9" font-family="Helvetica" text-anchor="middle" fill="#000">%s</text>' % (c.x, BED_D - c.y, n))
svg.append("</svg>"); open(os.path.join(J.OUT, "review", "one-plate-layout.svg"), "w").write("\n".join(svg))
