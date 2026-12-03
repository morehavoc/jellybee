"""Blender render of the Jellybee STL set.
  blender -b -P render.py -- <stl_dir> <out.png> <view> [W H] [samples]
views: hero | front | inside (shell, jar and tube hidden) | top | glb | usdz (export the scene instead of rendering)
"""
import bpy, os, sys, math, json, random
from mathutils import Vector

argv = sys.argv[sys.argv.index('--') + 1:]
src, out, view = argv[0], argv[1], argv[2]
W, Hh = (int(argv[3]), int(argv[4])) if len(argv) > 4 else (1400, 1400)
SAMPLES = int(argv[5]) if len(argv) > 5 else 160
meta = json.load(open(os.path.join(src, 'meta.json')))

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.engine = 'CYCLES'
try:
    prefs = bpy.context.preferences.addons['cycles'].preferences
    prefs.compute_device_type = 'METAL'
    prefs.get_devices()
    for d in prefs.devices: d.use = True
    sc.cycles.device = 'GPU'
except Exception:
    pass
sc.cycles.samples = SAMPLES
sc.cycles.use_denoising = True
sc.cycles.max_bounces = 16
sc.cycles.transmission_bounces = 16
sc.render.resolution_x, sc.render.resolution_y = W, Hh
sc.view_settings.view_transform = 'AgX'
sc.view_settings.look = 'AgX - Medium High Contrast'

def mat(name, color, rough=0.5, metal=0.0, emit=None, strength=0.0, glass=False, alpha=None, sss=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*color, 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    if glass:
        b.inputs['Transmission Weight'].default_value = 1.0
        b.inputs['IOR'].default_value = 1.5
    if emit:
        b.inputs['Emission Color'].default_value = (*emit, 1)
        b.inputs['Emission Strength'].default_value = strength
    if sss:
        b.inputs['Subsurface Weight'].default_value = sss
        b.inputs['Subsurface Radius'].default_value = (1.0, 0.6, 0.3)
        b.inputs['Subsurface Scale'].default_value = 2.0
    return m

M = {
    'shell': mat('shell', (0.035, 0.03, 0.025), 0.42),
    'bottom_plate': mat('bp', (0.03, 0.03, 0.03), 0.6),
    'deck': mat('deck', (0.02, 0.02, 0.02), 0.35),
    'trim_': mat('brass', (0.86, 0.62, 0.28), 0.22, 1.0),
    'glass_': mat('glass', (0.98, 0.99, 1.0), 0.02, glass=True),
    'diffuser_ring': mat('led', (1, 0.8, 0.3), 0.3, emit=(1.0, 0.72, 0.18), strength=6),
    'diffuser_lemniscate': mat('diff', (1, 0.85, 0.4), 0.5, emit=(1.0, 0.74, 0.16), strength=5),
    'led_lemniscate_pcb': mat('pcb2', (0.02, 0.02, 0.02), 0.5),
    'disc': mat('disc', (0.98, 0.62, 0.38), 0.4),     # PLA Pure Apricot
    'cone': mat('cone', (0.98, 0.62, 0.38), 0.4),
    'chute': mat('chute', (0.02, 0.02, 0.02), 0.35),  # PLA Pure Absolute Black
    'speaker_ring': mat('spkring', (0.035, 0.03, 0.025), 0.42),
    'speaker': mat('spk', (0.05, 0.05, 0.05), 0.5),
    'diffuser_ring': mat('dring', (1, 0.9, 0.6), 0.5, emit=(1.0, 0.74, 0.16), strength=5),
    'motor': mat('motor', (0.15, 0.15, 0.17), 0.35, 0.6),
    'pcb_': mat('pcb', (0.05, 0.25, 0.12), 0.45),
    'sensor_': mat('sens', (0.1, 0.1, 0.1), 0.4),
    'coupler': mat('steel', (0.75, 0.76, 0.78), 0.25, 1.0), 'shaft': mat('steel2', (0.75, 0.76, 0.78), 0.25, 1.0),
    'bearing': mat('bearing', (0.7, 0.72, 0.75), 0.2, 1.0), 'motor_mount': mat('mount', (0.04, 0.035, 0.03), 0.5),
    'bee_body': mat('bee', (1.0, 0.72, 0.02), 0.35, emit=(1.0, 0.7, 0.1), strength=0.6),
    'bee_stripes': mat('stripe', (0.01, 0.01, 0.01), 0.4),
    'bee_wings': mat('wing', (0.92, 0.95, 1.0), 0.25, alpha=None, sss=0.6),
}
def pick(n):
    best = None
    for k in M:
        if n.startswith(k) and (best is None or len(k) > len(best)): best = k
    return M[best] if best else mat('x', (0.5, 0.5, 0.5))

hide = set()
if view in ('inside', 'glbmech'):
    hide = {'shell', 'glass_jar', 'glass_tube', 'diffuser_lemniscate', 'speaker', 'speaker_ring'}
objs = {}
for f in sorted(os.listdir(src)):
    if not f.endswith('.stl'): continue
    n = f[:-4]
    if n in hide: continue
    bpy.ops.wm.stl_import(filepath=os.path.join(src, f))
    o = bpy.context.selected_objects[0]
    o.name = n
    o.scale = (0.001, 0.001, 0.001)
    o.data.materials.append(pick(n))
    bpy.ops.object.shade_auto_smooth(angle=math.radians(35))
    objs[n] = o

# ---- jelly beans ----
COLS = [(0.85, 0.05, 0.05), (1.0, 0.8, 0.05), (0.2, 0.65, 0.1), (0.45, 0.1, 0.55), (1.0, 0.4, 0.02), (0.95, 0.92, 0.85),
        (0.1, 0.35, 0.85), (0.95, 0.25, 0.5), (0.4, 0.22, 0.1), (0.05, 0.6, 0.7), (0.6, 0.8, 0.2), (0.3, 0.05, 0.05)]
bmats = [mat(f'bean{i}', c, 0.18, sss=0.25) for i, c in enumerate(COLS)]
random.seed(7)
EXPORT = view in ('glb', 'usdz', 'glbmech')
seg = (14, 7) if EXPORT else (24, 12)
bmeshes = []
for i, m_ in enumerate(bmats):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg[0], ring_count=seg[1], radius=1)
    pr = bpy.context.object
    bpy.ops.object.shade_smooth()
    pr.data.materials.append(m_)
    bmeshes.append(pr.data)
    bpy.data.objects.remove(pr)
pp = meta['params']
bl, bw, bt = pp['bean_l'], pp['bean_w'], pp['bean_t']
nb = [0]
def bean(x, y, z, rot=None):
    nb[0] += 1
    o = bpy.data.objects.new(f'bean_{nb[0]}', random.choice(bmeshes))
    bpy.context.collection.objects.link(o)
    o.location = (x / 1000, y / 1000, z / 1000)
    o.scale = (bl / 2000, bw / 2000, bt / 2000)
    o.rotation_euler = rot or (random.uniform(0, 6.28), random.uniform(0, 6.28), random.uniform(0, 6.28))
    return o
R = meta['beans_r'] - bw / 2 - 0.5
z0 = meta.get('tube_z', meta['top']) + 8
zmax = meta['fill_z'] - 12
z = z0
placed = []
cone_z = meta['cone_z']
while z < zmax:
    n = 0
    r = 0.0
    ring = 0
    pts = []
    for ring in range(6):
        rr = ring * 9.6
        cnt = max(1, int(2 * math.pi * rr / 11.5))
        off = random.uniform(0, 6.28)
        for k in range(cnt):
            a = off + 2 * math.pi * k / cnt
            pts.append((rr * math.cos(a) + random.uniform(-1.5, 1.5), rr * math.sin(a) + random.uniform(-1.5, 1.5)))
    for (x, y) in pts:
        if math.hypot(x, y) > R: continue
        zz = z + random.uniform(-2, 2)
        if zz < cone_z + 34 and math.hypot(x, y) < (26 - (zz - cone_z) * 22 / 34) + 6: continue
        bean(x, y, zz)
    z += 8.2
# a few in the dish
dx, dy = meta['dish']
for i in range(7):
    a = random.uniform(0, 6.28); r = random.uniform(0, 18)
    bean(dx + r * math.cos(a), dy + r * math.sin(a), 9 + random.uniform(0, 4), (0, 0, random.uniform(0, 6.28)))
if view == 'inside':
    # cutaway: drop beans that sit in front of the axis
    for o in list(bpy.data.objects):
        if o.name.startswith('bean_proto') or o.type != 'MESH' or o.name in objs: continue
        if o.location.y < 0.0 and o.location.z > 0.03: bpy.data.objects.remove(o)

if EXPORT:
    for o in bpy.data.objects:
        o.select_set(True)
    if view == 'glbmech':
        for o in list(bpy.data.objects):
            if o.name.startswith('bean_') and o.location.z > 0.03: bpy.data.objects.remove(o)
        for o in bpy.data.objects: o.select_set(True)
    if view in ('glb', 'glbmech'):
        bpy.ops.export_scene.gltf(filepath=out, export_format='GLB', export_apply=True, export_yup=True)
    else:
        bpy.ops.wm.usd_export(filepath=out, export_materials=True, generate_preview_surface=True)
    print('wrote', out)
    sys.exit(0)

# ---- world + lights ----
world = bpy.data.worlds.new('w'); sc.world = world; world.use_nodes = True
bg = world.node_tree.nodes['Background']; bg.inputs['Color'].default_value = (0.012, 0.011, 0.014, 1); bg.inputs['Strength'].default_value = 1.0
bpy.ops.mesh.primitive_plane_add(size=4, location=(0, 0, 0))
floor = bpy.context.object
floor.data.materials.append(mat('floor', (0.025, 0.018, 0.013), 0.3))   # dark walnut-ish table
def area(name, loc, size, energy, color=(1, 0.95, 0.9)):
    l = bpy.data.lights.new(name, 'AREA'); l.size = size; l.energy = energy; l.color = color
    o = bpy.data.objects.new(name, l); bpy.context.collection.objects.link(o); o.location = loc
    d = Vector((0, 0, 0.13)) - Vector(loc); o.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
area('key', (0.55, -0.7, 0.75), 0.6, 28)
area('rim', (-0.6, 0.55, 0.6), 0.5, 22, (0.85, 0.9, 1.0))
area('fill', (-0.6, -0.6, 0.25), 0.8, 5)

cam_d = bpy.data.cameras.new('cam'); cam = bpy.data.objects.new('cam', cam_d); bpy.context.collection.objects.link(cam); sc.camera = cam
target = Vector((0.01, -0.01, 0.15))
if view == 'hero':
    cam.location = (0.52, -0.72, 0.36); cam_d.lens = 70
elif view == 'front':
    cam.location = (0.0, -0.95, 0.16); cam_d.lens = 80; target = Vector((0.02, 0, 0.15))
elif view == 'inside':
    cam.location = (0.35, -0.55, 0.32); cam_d.lens = 60; target = Vector((0.02, -0.01, 0.1))
elif view == 'top':
    cam.location = (0.0, -0.12, 0.75); cam_d.lens = 60; target = Vector((0.01, 0, 0.1))
cam.rotation_euler = (target - cam.location).to_track_quat('-Z', 'Y').to_euler()
cam_d.dof.use_dof = view == 'hero'
cam_d.dof.focus_distance = (target - cam.location).length
cam_d.dof.aperture_fstop = 5.6
sc.render.filepath = out
bpy.ops.render.render(write_still=True)
print('wrote', out)
