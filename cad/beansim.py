"""Rigid-body bean simulation of the metering mechanism (Blender / Bullet), from the real STLs.
  blender -b -P beansim.py -- <stl_dir> <out_dir> [beans=250] [seconds=12] [deg_per_s=90] [seed=1] [render=1] [tag] [views=whole,section,cut34,top]
Units are mm (gravity 9810 mm/s2). The disc and cone turn clockwise at a fixed speed (so the sim cannot show a stall:
a real motor would stop where the sim pushes through). Writes beansim.json (drop times, beans per pocket pass, where
every bean ended up) and, with render=1, frames + beansim.mp4."""
import bpy, os, sys, math, json, random
from mathutils import Vector, Euler
argv = sys.argv[sys.argv.index('--') + 1:]
src, out = argv[0], argv[1]
NB = int(argv[2]) if len(argv) > 2 else 250
SECS = float(argv[3]) if len(argv) > 3 else 12.0
SPEED = float(argv[4]) if len(argv) > 4 else 90.0
SEED = int(argv[5]) if len(argv) > 5 else 1
RENDER = (argv[6] != '0') if len(argv) > 6 else True
TAG = argv[7] if len(argv) > 7 else 'beansim'
FRIC = float(os.environ.get('JB_FRICTION', '0.35'))     # bean-to-everything friction (0.35 is a guess; candy shells may be stickier)
os.makedirs(out, exist_ok=True)
meta = json.load(open(os.path.join(src, 'meta.json')))
pp = meta['params']
FPS, SETTLE = 120, 2.0
random.seed(SEED)

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.fps = FPS
sc.frame_start, sc.frame_end = 1, int((SETTLE + SECS) * FPS)
sc.gravity = (0, 0, -9810)
bpy.ops.rigidbody.world_add()
rw = sc.rigidbody_world
rw.substeps_per_frame = 12
rw.solver_iterations = 30
rw.point_cache.frame_start, rw.point_cache.frame_end = sc.frame_start, sc.frame_end
rw.use_split_impulse = True

COL = {'deck': (0.12, 0.12, 0.12, 1), 'trim_crown': (0.8, 0.6, 0.25, 1), 'trim_plinth': (0.8, 0.6, 0.25, 1), 'trim_dish': (0.8, 0.6, 0.25, 1),
       'disc': (0.98, 0.62, 0.38, 1), 'cone': (0.98, 0.62, 0.38, 1), 'chute': (0.2, 0.2, 0.2, 1), 'glass_tube': (0.7, 0.85, 1, 0.15)}
def load(n, kinematic=False):
    bpy.ops.wm.stl_import(filepath=os.path.join(src, n + '.stl'))
    o = bpy.context.selected_objects[0]; o.name = n
    o.color = COL.get(n, (0.5, 0.5, 0.5, 1))
    bpy.context.view_layer.objects.active = o
    bpy.ops.rigidbody.object_add(type='PASSIVE')
    rb = o.rigid_body
    rb.collision_shape = 'MESH'; rb.mesh_source = 'BASE'
    rb.friction = FRIC; rb.restitution = 0.15
    rb.use_margin = True; rb.collision_margin = 0.02
    rb.kinematic = kinematic
    return o
fixed = [load(n) for n in ('deck', 'trim_crown', 'glass_tube', 'chute', 'trim_plinth', 'trim_dish')]
moving = [load(n, True) for n in ('disc', 'cone')]
# a table under everything
bpy.ops.mesh.primitive_plane_add(size=1200, location=(0, 0, 0))
table = bpy.context.object; table.color = (0.3, 0.25, 0.2, 1)
bpy.ops.rigidbody.object_add(type='PASSIVE'); table.rigid_body.friction = 0.5; table.rigid_body.collision_shape = 'BOX'
for o in moving:
    o.rotation_mode = 'XYZ'
    o.keyframe_insert('rotation_euler', frame=1)
    o.keyframe_insert('rotation_euler', frame=int(SETTLE * FPS))
    o.rotation_euler = (0, 0, -math.radians(SPEED * SECS))      # clockwise seen from above
    o.keyframe_insert('rotation_euler', frame=sc.frame_end)
    for fc in o.animation_data.action.fcurves if hasattr(o.animation_data.action, 'fcurves') else []:
        for k in fc.keyframe_points: k.interpolation = 'LINEAR'
try:
    for o in moving:
        act = o.animation_data.action
        for layer in act.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    for fc in bag.fcurves:
                        for k in fc.keyframe_points: k.interpolation = 'LINEAR'
except Exception as e:
    pass

# beans: ellipsoids, sizes drawn from his measurements (length 14.6-16.0, diameter 8.5-9.4), about 1.1 g each
BC = [(0.85, 0.05, 0.05, 1), (1.0, 0.8, 0.05, 1), (0.2, 0.65, 0.1, 1), (0.45, 0.1, 0.55, 1), (1.0, 0.4, 0.02, 1), (0.95, 0.92, 0.85, 1),
      (0.1, 0.35, 0.85, 1), (0.95, 0.25, 0.5, 1), (0.4, 0.22, 0.1, 1), (0.05, 0.6, 0.7, 1)]
bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, radius=1)
proto = bpy.context.object
beans = []
R = meta['beans_r'] - 9
z = meta['tube_z'] + 30
layer = 0
while len(beans) < NB:
    pts = []
    for ix in range(-3, 4):
        for iy in range(-5, 6):
            x, y = ix * 17.5 + (layer % 2) * 6, iy * 10.8 + (layer % 2) * 4
            if math.hypot(x, y) < R and math.hypot(x, y) > (16 if z < meta['cone_z'] + 40 else 0): pts.append((x, y))
    random.shuffle(pts)
    for x, y in pts:
        if len(beans) >= NB: break
        o = proto.copy(); o.data = proto.data
        sc.collection.objects.link(o)
        L = random.uniform(14.6, 16.0); D = random.uniform(8.5, 9.4)
        o.scale = (L / 2, D / 2, D / 2)
        o.location = (x, y, z + random.uniform(-0.5, 0.5))
        o.rotation_euler = (random.uniform(0, 6.28), random.uniform(-0.25, 0.25), random.uniform(-0.2, 0.2))
        o.color = random.choice(BC)
        beans.append(o)
    z += 11.0; layer += 1
bpy.data.objects.remove(proto)
bpy.context.view_layer.update()
for o in beans:
    bpy.context.view_layer.objects.active = o
    o.select_set(True)
    bpy.ops.rigidbody.object_add(type='ACTIVE')
    rb = o.rigid_body
    rb.collision_shape = 'CONVEX_HULL'; rb.mass = 1.1e-3; rb.friction = FRIC; rb.restitution = 0.15
    rb.use_margin = True; rb.collision_margin = 0.02
    rb.use_deactivation = False
    rb.linear_damping = 0.02; rb.angular_damping = 0.05
    o.select_set(False)

# camera + render setup. Three views of the same run:
#   whole   = everything, tube hidden
#   section = cut on the vertical plane through the axis and the exit, seen square-on (bean in the pocket -> slot -> chute -> dish)
#   cut34   = the same cut, seen from above and in front
#   top     = straight down with the crown, cone and pile hidden: only the beans that are in pockets
if RENDER:
    sc.render.engine = 'BLENDER_WORKBENCH'
    sh = sc.display.shading
    sh.light = 'STUDIO'; sh.color_type = 'OBJECT'; sh.show_cavity = True; sh.show_shadows = False; sh.show_object_outline = True
    sc.render.resolution_x, sc.render.resolution_y = 1280, 720
    w = bpy.data.worlds.new('w'); sc.world = w; w.color = (0.93, 0.93, 0.93)
    table.color = (0.75, 0.75, 0.75, 1)
    bpy.data.objects['glass_tube'].hide_render = True      # still collides; hidden so the beans can be seen
    _ex = math.radians(pp['exit_deg'])
    U = Vector((math.cos(_ex), math.sin(_ex), 0)); N = Vector((math.sin(_ex), -math.cos(_ex), 0))   # N points at the viewer
    bpy.ops.mesh.primitive_cube_add(size=1, location=N * 300 + Vector((0, 0, 200)), rotation=(0, 0, _ex))
    cutter = bpy.context.object; cutter.scale = (1200, 600, 800); cutter.hide_render = True; cutter.display_type = 'WIRE'
    cut_mods = []
    for o in fixed + moving:
        m = o.modifiers.new('cut', 'BOOLEAN'); m.operation = 'DIFFERENCE'; m.object = cutter
        try: m.solver = 'EXACT'
        except Exception: pass
        cut_mods.append(m)
    def mkcam(name, loc, tgt, ortho=None, lens=50):
        cd = bpy.data.cameras.new(name); c = bpy.data.objects.new(name, cd); sc.collection.objects.link(c)
        cd.clip_start, cd.clip_end, cd.lens = 1, 5000, lens
        if ortho: cd.type = 'ORTHO'; cd.ortho_scale = ortho
        c.location = loc; c.rotation_euler = (Vector(tgt) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
        return c
    CAMS = {
        'whole': mkcam('whole', (330, -370, 300), (50, -30, 62)),
        'section': mkcam('section', U * 48 + N * 900 + Vector((0, 0, 72)), U * 48 + Vector((0, 0, 72)), ortho=265),
        'cut34': mkcam('cut34', U * 150 + N * 330 + Vector((0, 0, 250)), U * 45 + Vector((0, 0, 70)), lens=45),
        'top': mkcam('top', (0, 0, 900), (0, 0, 0), ortho=195),
    }
    VIEWS = [v for v in (argv[8].split(',') if len(argv) > 8 else ['whole'])]
    def set_view(v):
        cut = v in ('section', 'cut34')
        for m in cut_mods: m.show_render = cut; m.show_viewport = cut
        for n in ('trim_crown', 'cone'): bpy.data.objects[n].hide_render = (v == 'top')
        for o in beans:
            p = o.matrix_world.translation
            if cut: o.hide_render = p.dot(N) > 3.0
            elif v == 'top': o.hide_render = p.z > DISC_TOP + 1.0
            else: o.hide_render = False
        sc.camera = CAMS[v]

DECK_B = meta['top'] - pp['deck_t']
DISC_TOP = meta['disc_z'] + pp['disc_t']
EXA = math.radians(pp['exit_deg'])
GUARD_Z = meta['guard_z']
GH = math.radians(meta.get('guard_half_deg', 24))
# ---- pinch detector (added 2026-12-05 after his real test showed a jam the first version could not see) ----
# The disc and cone are driven at a fixed speed with unlimited force, so a bean caught between a moving part and a
# fixed part is simply pushed into both. That squeeze is the trace of a real jam: a bean that is more than PINCH_MM
# inside a MOVING part and more than PINCH_MM inside a FIXED part at the same moment is counted as a pinch.
from mathutils.bvhtree import BVHTree
PINCH_MM = 0.7
def _bvh(name):
    me = bpy.data.objects[name].data
    return BVHTree.FromPolygons([v.co.copy() for v in me.vertices], [tuple(p.vertices) for p in me.polygons])
BV_FIXED = {n: _bvh(n) for n in ('trim_crown', 'deck')}
BV_MOVING = {n: _bvh(n) for n in ('cone', 'disc')}
_DIRS = [Vector(d).normalized() for d in ((1,0,0),(-1,0,0),(0,1,0),(0,-1,0),(0,0,1),(0,0,-1),(.7,.7,0),(-.7,.7,0),(.7,-.7,0),(-.7,-.7,0),
                                             (.7,0,.7),(-.7,0,.7),(.7,0,-.7),(-.7,0,-.7),(0,.7,.7),(0,-.7,.7),(0,.7,-.7),(0,-.7,-.7))]
def _depth(bvh, pts):
    worst = 0.0
    for q in pts:
        loc, nrm, idx, dist = bvh.find_nearest(q, 6.0)
        if loc is not None and (q - loc).dot(nrm) < 0 and dist > worst: worst = dist
    return worst
pinch_now = {}      # bean -> (start time, moving part, fixed part, worst depth)
pinches = []
def check_pinches(t):
    inv = {n: bpy.data.objects[n].matrix_world.inverted() for n in BV_MOVING}
    seen = set()
    for o in beans:
        p = o.matrix_world.translation
        if state[o.name] != 'in' or p.z > GUARD_Z + 30 or p.z < DISC_TOP - 12: continue
        mw = o.matrix_world
        pts = [mw @ d for d in _DIRS]                         # points on the bean's surface (unit sphere scaled by the bean)
        df = max(((_depth(bv, pts), n) for n, bv in BV_FIXED.items()))
        if df[0] < PINCH_MM: continue
        dm = max(((_depth(bv, [inv[n] @ q for q in pts]), n) for n, bv in BV_MOVING.items()))
        if dm[0] < PINCH_MM: continue
        seen.add(o.name)
        st = pinch_now.get(o.name)
        pinch_now[o.name] = (st[0] if st else t, dm[1], df[1], max(min(df[0], dm[0]), st[3] if st else 0))
    for name in [k for k in pinch_now if k not in seen]:
        st = pinch_now.pop(name)
        pinches.append(dict(start=round(st[0], 2), seconds=round(t - st[0], 2), moving=st[1], fixed=st[2], depth_mm=round(st[3], 2)))

forced = set()      # beans carried under the guard while sticking up out of their pocket (a real guard would stop these)
state = {o.name: 'in' for o in beans}
drops = []
fdir = os.path.join(out, TAG + '_frames')
if RENDER: os.makedirs(fdir, exist_ok=True)
nf = 0
for f in range(sc.frame_start, sc.frame_end + 1):
    sc.frame_set(f)
    t = f / FPS - SETTLE
    for o in beans:
        p = o.matrix_world.translation
        if state[o.name] == 'in' and p.z < DECK_B - 2 and math.hypot(p.x, p.y) < 60:
            state[o.name] = 'dropped'; drops.append(round(t, 3))
        if state[o.name] == 'in' and t > 0 and 24 < math.hypot(p.x, p.y) < 44 and p.z < GUARD_Z + 6:
            da = (math.atan2(p.y, p.x) - EXA + math.pi) % (2 * math.pi) - math.pi
            if abs(da) < GH - 0.25:                       # well under the guard (past its leading edge)
                m = o.matrix_world.to_3x3().normalized(); sx, sy, sz = o.scale
                top = p.z + math.sqrt((sx * m[2][0]) ** 2 + (sy * m[2][1]) ** 2 + (sz * m[2][2]) ** 2)
                if top > GUARD_Z + 0.6: forced.add(o.name)   # the bean's top is inside the guard: a real guard would stop it
    if f % 3 == 0 and t > 0: check_pinches(t)
    if RENDER and f % 4 == 0 and t > -0.3:
        for v in VIEWS:
            set_view(v)
            sc.render.filepath = os.path.join(fdir, v + '_%05d.png' % nf)
            bpy.ops.render.render(write_still=True)
        nf += 1
    if f % 120 == 0: print('t=%.1f dropped=%d' % (t, len(drops)), flush=True)

# where did every bean end up
dx, dy = meta['dish']
end = dict(dish=0, tube=0, chute_or_spout=0, under_disc=0, elsewhere=0)
for o in beans:
    p = o.matrix_world.translation
    if state[o.name] == 'in':
        end['tube' if p.z > meta['disc_z'] - 1 else 'under_disc'] += 1
    elif math.hypot(p.x - dx, p.y - dy) < 31 and p.z < 25: end['dish'] += 1
    elif p.z > 20: end['chute_or_spout'] += 1
    else: end['elsewhere'] += 1
# beans per pocket: at time t the pocket over the exit is number round((exit_deg + SPEED * t) / 45)
npass = int(SPEED * SECS / 45.0)
k0 = round(pp['exit_deg'] / 45.0)
counts = [0] * (npass + 1)
run = [d for d in drops if d > 0]
for d in run:
    i = round((pp['exit_deg'] + SPEED * d) / 45.0) - k0
    counts[max(0, min(npass, i))] += 1
hist = {str(k): counts.count(k) for k in sorted(set(counts))}
res = dict(friction=FRIC, beans=NB, seconds=SECS, deg_per_s=SPEED, seed=SEED, dropped_while_settling=len([d for d in drops if d <= 0]),
           dropped_while_turning=len(run), pocket_passes=npass, beans_per_pass_histogram=hist, beans_per_pass=counts, drop_times=drops, ended=end, forced_under_guard=len(forced),
           pinches=len(pinches) + len(pinch_now), pinch_seconds=round(sum(x['seconds'] for x in pinches), 2), pinch_list=pinches[:60],
           pinch_by_pair={k: sum(1 for x in pinches if x['moving'] + '/' + x['fixed'] == k) for k in set(x['moving'] + '/' + x['fixed'] for x in pinches)})
json.dump(res, open(os.path.join(out, TAG + '.json'), 'w'), indent=1)
print(json.dumps({k: v for k, v in res.items() if k not in ('drop_times', 'pinch_list')}, indent=1))
