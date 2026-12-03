"""Mechanism diagrams cut from the real CAD model (so they can't drift from it).
  .venv/bin/python diagrams.py <out_dir>
Writes section-AA.svg (vertical section through the bean path) and plan-disc.svg (horizontal section through the
metering disc), each with labelled callouts.
"""
import math, os, sys
OUT = sys.argv[1]
import jellybee as J
from build123d import Plane, Vector, Face, Rectangle, Pos, Rot

P = J.p
ux, uy = J.ux, J.uy

COL = {  # fill, stroke
    'shell': ('#3a332c', '#1b1713'), 'trim_plinth': ('#c9a04a', '#7a5d22'), 'deck': ('#4b433b', '#1b1713'),
    'disc': ('#f7a06a', '#8a4a20'), 'cone': ('#f7a06a', '#8a4a20'), 'guard': ('#f7a06a', '#8a4a20'),
    'glass_tube': ('#bfe6f5', '#5aa6c4'), 'glass_jar': ('#dceef7', '#7fb4cc'), 'diffuser_ring': ('#fff2a8', '#e0a800'),
    'chute': ('#2a2a2a', '#000'), 'trim_dish': ('#d9ad55', '#7a5d22'), 'motor': ('#5d6168', '#26282c'),
    'coupler': ('#b8bcc2', '#55595f'), 'shaft': ('#9aa0a8', '#44484e'), 'bearing_625': ('#d0d4da', '#55595f'),
    'motor_mount': ('#4b433b', '#1b1713'), 'bottom_plate': ('#2e2925', '#111'), 'sensor_beam': ('#d23c3c', '#6b1010'),
    'trim_wire': ('#c9a04a', '#7a5d22'), 'trim_crown': ('#c9a04a', '#7a5d22'), 'bee_body': ('#ffc800', '#7a5d00'), 'bee_stripes': ('#111', '#000'),
    'bee_wings': ('#eef4ff', '#99a'), 'diffuser_lemniscate': ('#ffe9a0', '#d0a000'), 'led_lemniscate_pcb': ('#1d5a2e', '#0b2a14'),
}

def faces_on(plane, names, size=800):
    big = plane * Rectangle(size, size)
    big = big.face() if hasattr(big, 'face') else big
    out = []
    for n in names:
        if n not in J.parts: continue
        shp = J.parts[n]
        try:
            sec = shp & big
        except Exception:
            continue
        for f in sec.faces():
            loops = []
            for w in [f.outer_wire()] + list(f.inner_wires()):
                pts = []
                for e in w.order_edges() if hasattr(w, 'order_edges') else w.edges():
                    k = 2 if e.geom_type == 'LINE' else 96
                    for i in range(k):
                        v = plane.to_local_coords(e.position_at(i / k))
                        pts.append((v.X, v.Y))
                loops.append(pts)
            out.append((n, loops))
    return out

def svg_paths(faces, sx, sy, ox, oy, hatch=True):
    s = []
    for n, loops in faces:
        fill, stroke = COL.get(n, ('#888', '#333'))
        d = ' '.join('M ' + ' L '.join(f'{ox + x * sx:.2f},{oy - y * sy:.2f}' for x, y in L) + ' Z' for L in loops)
        op = '0.55' if n.startswith('glass') else '1'
        s.append(f'<path d="{d}" fill="{fill}" fill-opacity="{op}" fill-rule="evenodd" stroke="{stroke}" stroke-width="0.8"/>')
        if hatch and not n.startswith('glass') and not n.startswith('led') and not n.startswith('bee'):
            s.append(f'<path d="{d}" fill="url(#hatch)" fill-rule="evenodd" stroke="none"/>')
    return '\n'.join(s)

def callout(x, y, tx, ty, text, anchor='start'):
    return (f'<circle cx="{x:.1f}" cy="{y:.1f}" r="2.6" fill="#111"/>'
            f'<polyline points="{x:.1f},{y:.1f} {tx:.1f},{ty:.1f} {tx + (8 if anchor == "start" else -8):.1f},{ty:.1f}" fill="none" stroke="#111" stroke-width="1"/>'
            f'<text x="{tx + (12 if anchor == "start" else -12):.1f}" y="{ty + 4:.1f}" font-size="13" text-anchor="{anchor}" fill="#111">{text}</text>')

HEAD = '''<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" font-family="-apple-system,Helvetica,sans-serif">
<defs><pattern id="hatch" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)">
<line x1="0" y1="0" x2="0" y2="6" stroke="#000" stroke-opacity="0.18" stroke-width="1"/></pattern>
<marker id="arr" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="#c0392b"/></marker></defs>
<rect width="100%" height="100%" fill="#fbf8f1"/>
'''

# ---------------- Section A-A: vertical plane through the axis and the exit ----------------
plane = Plane(origin=(0, 0, 0), x_dir=(ux, uy, 0), z_dir=(uy, -ux, 0))
names = ['trim_plinth', 'bottom_plate', 'shell', 'deck', 'motor_mount', 'motor', 'coupler', 'shaft', 'bearing_625', 'disc', 'cone',
         'trim_crown', 'glass_tube', 'glass_jar', 'chute', 'sensor_beam', 'trim_dish', 'trim_wire', 'bee_body', 'bee_stripes']
F = faces_on(plane, names)
W, Hh = 1340, 1000
sc = 2.2
ox, oy = 640, 940
TOP = J.TOP
X = lambda v: ox + v * sc
Y = lambda v: oy - v * sc
body = svg_paths(F, sc, sc, ox, oy)
# bean path arrow
pr = P.pocket_r
endr = J.SP_OUT
bean_path = (f'<path d="M {X(pr - 30)},{Y(TOP + 34)} Q {X(pr - 10)},{Y(TOP + 16)} {X(pr)},{Y(TOP + 6)} L {X(pr)},{Y(J.floor_z(pr) + 6)} '
             f'L {X(J.CH_END)},{Y(J.floor_z(J.CH_END) + 6)} L {X(endr)},{Y(J.spout_floor(endr) + 5)} Q {X(endr + 10)},{Y(J.spout_floor(endr) - 2)} {X(endr + 16)},{Y(10)}" '
             f'fill="none" stroke="#c0392b" stroke-width="2.5" stroke-dasharray="7 5" marker-end="url(#arr)"/>')
# a bean drawn in the pocket
bean = f'<ellipse cx="{X(pr)}" cy="{Y(J.BRG_TOP + P.bean_t / 2)}" rx="{P.bean_w / 2 * sc}" ry="{P.bean_t / 2 * sc}" fill="#e3342f" stroke="#7a1010"/>'
L = []
L.append(callout(X(0), Y(J.fill_z + 22), X(-120), Y(J.fill_z + 40), 'Bee on a brass wire: the fill mark', 'end'))
L.append(callout(X(-P.jar_od / 2 + 2), Y(TOP + 150), X(-120), Y(TOP + 150), 'Bell jar in the gold crown (lifts off)', 'end'))
L.append(callout(X(-P.tube_od / 2 + 1), Y(TOP + 100), X(-120), Y(TOP + 112), '4 in acrylic tube: holds the beans, rim = max fill', 'end'))
L.append(callout(X(-12), Y(J.cone_z + 20), X(-120), Y(TOP + 70), 'Cone + agitator arms: carry the pile, stir it', 'end'))
L.append(callout(X(-30), Y(TOP + 5), X(-120), Y(TOP + 32), 'Disc: 8 pockets, set-screw hub', 'end'))
L.append(callout(X(-P.tube_od / 2 - 12), Y(TOP + 5), X(-120), Y(TOP + 10), 'Crown: jar collar + tube seat + guard, one part', 'end'))
L.append(callout(X(-18), Y(J.m_top + 2), X(-120), Y(J.m_top + 22), 'Motor hanger: bolted up to the deck', 'end'))
L.append(callout(X(0), Y(TOP - 3.5), X(-120), Y(TOP - 16), '625 bearing: steadies the rod, carries the disc', 'end'))
L.append(callout(X(0), Y(J.m_top + 10), X(-120), Y(J.m_top - 2), 'Coupler + 5 mm rod (cut to 44)', 'end'))
L.append(callout(X(-12), Y(J.m_top - 12), X(-120), Y(J.m_top - 30), 'NEMA 17, 40 mm (TMC2209, quiet)', 'end'))
L.append(callout(X(pr + 4), Y(J.GUARD_Z + 3), X(150), Y(TOP + 50), 'Guard (part of the crown): no pile above the exit'))
L.append(callout(X(pr), Y(TOP - 3), X(150), Y(TOP + 10), 'Exit slot in the deck'))
L.append(callout(X(J.BB_R), Y(J.BB_Z), X(150), Y(TOP - 14), 'IR break-beam: counts every bean'))
L.append(callout(X(56), Y(J.roof_z(56) + 1), X(150), Y(TOP - 2), '35° chute: closed duct, ends inside the shell'))
L.append(callout(X(endr - 6), Y(J.spout_floor(endr - 6) - 4), X(170), Y(52), 'Gold spout (part of the tray)'))
L.append(callout(X(J.dish_r), Y(8), X(150), Y(-12), 'Honey-pot dish'))
svg = HEAD.format(w=W, h=Hh) + f'<text x="24" y="38" font-size="22" font-weight="600" fill="#111">Jellybee v0.4: section A–A through the bean path</text>' \
    f'<text x="24" y="60" font-size="13" fill="#555">Cut from the CAD model on the vertical plane through the axis and the exit (front-right). Scale {sc:.1f} px/mm. Red dashes: path of one bean.</text>' \
    + body + bean + bean_path + ''.join(L) + \
    f'<line x1="{X(0)}" y1="{Y(-5)}" x2="{X(0)}" y2="{Y(J.fill_z + 40)}" stroke="#555" stroke-width="0.8" stroke-dasharray="12 4 2 4"/>' \
    f'<text x="{X(0) + 4}" y="{Y(-2)}" font-size="11" fill="#555">axis</text></svg>'
open(os.path.join(OUT, 'section-AA.svg'), 'w').write(svg)

# ---------------- Plan: horizontal cut through the metering disc ----------------
zc = J.DISC_Z + P.disc_t / 2
pl = Plane(origin=(0, 0, zc), x_dir=(1, 0, 0), z_dir=(0, 0, 1))
F2 = faces_on(pl, ['disc', 'shaft'])
pg = Plane(origin=(0, 0, J.GUARD_Z + 1.5), x_dir=(1, 0, 0), z_dir=(0, 0, 1))
G = faces_on(pg, ['trim_crown'])
W2, H2 = 1100, 820
s2 = 6.0
ox2, oy2 = 430, 430
X2 = lambda v: ox2 + v * s2
Y2 = lambda v: oy2 - v * s2
body2 = svg_paths(F2, s2, s2, ox2, oy2, hatch=False)
guard = svg_paths(G, s2, s2, ox2, oy2, hatch=False).replace('fill-opacity="1"', 'fill-opacity="0.45"')
ex, ey = pr * ux, pr * uy
exit_c = (f'<rect x="{X2(ex) - J.EXIT_L / 2 * s2}" y="{Y2(ey) - J.EXIT_W / 2 * s2}" width="{J.EXIT_L * s2}" height="{J.EXIT_W * s2}" rx="{J.EXIT_W / 2 * s2}" '
          f'transform="rotate({-(P.exit_deg + 90)} {X2(ex)} {Y2(ey)})" fill="none" stroke="#c0392b" stroke-width="2" stroke-dasharray="6 4"/>')
# beans in pockets (upstream of the exit), rotation is counter-clockwise viewed from above
beans = ''
for k in range(P.pockets):
    a = 2 * math.pi * k / P.pockets
    ang = math.degrees(a)
    rel = (ang - P.exit_deg) % 360
    if rel < 330:
        bx, by = pr * math.cos(a), pr * math.sin(a)
        beans += f'<ellipse cx="{X2(bx)}" cy="{Y2(by)}" rx="{P.bean_l / 2 * s2}" ry="{P.bean_w / 2 * s2}" transform="rotate({-(ang + 90)} {X2(bx)} {Y2(by)})" fill="#e3342f" stroke="#7a1010"/>'
# rotation arrow (clockwise in this view so pockets reach the exit after passing under the guard)
ra = 52
arc = f'<path d="M {X2(ra * math.cos(math.radians(80)))},{Y2(ra * math.sin(math.radians(80)))} A {ra * s2} {ra * s2} 0 0 1 {X2(ra * math.cos(math.radians(20)))},{Y2(ra * math.sin(math.radians(20)))}" fill="none" stroke="#c0392b" stroke-width="3" marker-end="url(#arr)"/>'
steps = [
    ('1', 'Fill', 'Under the pile, each pocket catches exactly one bean (the ribs stir the beans so they don’t bridge).'),
    ('2', 'Carry', 'The disc turns, and the pocket slides under the guard. Extra beans are wiped off at its leading edge.'),
    ('3', 'Drop', 'Over the exit hole the bean falls out of the pocket into the chute.'),
    ('4', 'Count', 'The IR break-beam sees it. The firmware stops after N beans, so missed or double pockets don’t matter.'),
    ('5', 'Unjam', 'No bean for a few seconds: reverse a little and retry; the TMC2209 also senses a stall.'),
]
st = ''
for i, (n, t, d) in enumerate(steps):
    y = 200 + i * 92
    st += (f'<circle cx="826" cy="{y}" r="15" fill="#f2b418" stroke="#8a6408"/><text x="826" y="{y + 5}" font-size="15" font-weight="700" text-anchor="middle">{n}</text>'
           f'<text x="850" y="{y + 5}" font-size="16" font-weight="600">{t}</text>'
           f'<foreignObject x="850" y="{y + 12}" width="230" height="80"><div xmlns="http://www.w3.org/1999/xhtml" style="font:13px -apple-system,Helvetica;color:#333;line-height:1.35">{d}</div></foreignObject>')
tags = (f'<text x="{X2(ex) + 70}" y="{Y2(ey) + 70}" font-size="13" fill="#c0392b">exit slot (below)</text>'
        f'<line x1="{X2(ex) + 12}" y1="{Y2(ey) + 40}" x2="{X2(ex) + 66}" y2="{Y2(ey) + 66}" stroke="#c0392b"/>'
        f'<text x="{X2(52 * math.cos(math.radians(-60)))+20}" y="{Y2(52 * math.sin(math.radians(-60)))+40}" font-size="13" fill="#333">crown + guard (shaded)</text>'
        f'<text x="{X2(ra * math.cos(math.radians(50))) + 10}" y="{Y2(ra * math.sin(math.radians(50))) - 8}" font-size="13" fill="#c0392b">disc turns</text>'
        f'<text x="{X2(-48)}" y="{Y2(-58)}" font-size="13" fill="#336"></text>')
svg2 = HEAD.format(w=W2, h=H2) + '<text x="24" y="38" font-size="22" font-weight="600" fill="#111">Jellybee v0.4: the metering disc, from above</text>' \
    f'<text x="24" y="60" font-size="13" fill="#555">Horizontal cut through the disc (from the CAD). Ø{P.disc_d:.0f} mm, {P.pockets} pockets at R{P.pocket_r:.0f}, sized for a {P.bean_l:.0f}×{P.bean_w:.0f}×{P.bean_t:.1f} mm bean (largest measured). Front is down.</text>' \
    + body2 + beans + guard + exit_c + arc + tags + st + '</svg>'
open(os.path.join(OUT, 'plan-disc.svg'), 'w').write(svg2)
print('ok')
