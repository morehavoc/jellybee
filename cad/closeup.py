"""blender -b -P closeup.py -- <out.png> <dx,dy,dz view dir> <stl> [stl...]: one large workbench view of one or more parts (each a different colour)"""
import bpy, os, sys
from mathutils import Vector
argv = sys.argv[sys.argv.index('--') + 1:]
out, d, files = argv[0], Vector([float(v) for v in argv[1].split(',')]), argv[2:]
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.engine = 'BLENDER_WORKBENCH'
sh = sc.display.shading
sh.light = 'STUDIO'; sh.show_cavity = True; sh.cavity_type = 'BOTH'; sh.show_shadows = False; sh.color_type = 'OBJECT'; sh.show_object_outline = True
sc.render.resolution_x, sc.render.resolution_y = 1400, 1100
w = bpy.data.worlds.new('w'); sc.world = w; w.color = (0.92, 0.92, 0.92)
COL = [(0.85, 0.6, 0.3, 1), (0.3, 0.5, 0.8, 1), (0.4, 0.75, 0.4, 1), (0.8, 0.35, 0.35, 1), (0.6, 0.6, 0.65, 1), (0.75, 0.5, 0.8, 1), (0.9, 0.85, 0.4, 1), (0.3, 0.3, 0.3, 1)]
mn = Vector((1e9,) * 3); mx = Vector((-1e9,) * 3)
for i, f in enumerate(files):
    alpha = 1.0
    if f.endswith('@'): f = f[:-1]; alpha = 0.25
    bpy.ops.wm.stl_import(filepath=f)
    o = bpy.context.selected_objects[0]
    c = list(COL[i % len(COL)]); c[3] = alpha; o.color = c
    for cnr in o.bound_box:
        v = o.matrix_world @ Vector(cnr)
        mn = Vector(map(min, mn, v)); mx = Vector(map(max, mx, v))
c = (mn + mx) / 2; R = (mx - mn).length / 2
cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); sc.collection.objects.link(cam); sc.camera = cam
cd.type = 'ORTHO'; cd.ortho_scale = R * 2.2; cd.clip_end = 10000; cd.clip_start = 0.1
cam.location = c + d.normalized() * R * 4
cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y').to_euler()
sc.render.filepath = out
bpy.ops.render.render(write_still=True)
