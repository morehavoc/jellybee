"""blender -b -P partshots.py -- <stl_dir> <out_dir> [names...]: 2 quick views of each part (top-ish and underside) on one image"""
import bpy, os, sys, math
from mathutils import Vector
argv = sys.argv[sys.argv.index('--') + 1:]
src, out = argv[0], argv[1]
only = argv[2:]
os.makedirs(out, exist_ok=True)
for f in sorted(os.listdir(src)):
    if not f.endswith('.stl'): continue
    n = f[:-4]
    if only and n not in only: continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = 'BLENDER_WORKBENCH'
    sc.display.shading.light = 'STUDIO'; sc.display.shading.show_cavity = True; sc.display.shading.cavity_type = 'BOTH'
    sc.display.shading.show_shadows = False; sc.display.shading.color_type = 'SINGLE'; sc.display.shading.single_color = (0.85, 0.6, 0.35)
    sc.display.shading.show_object_outline = True
    sc.render.resolution_x, sc.render.resolution_y = 800, 700
    sc.render.film_transparent = False
    w = bpy.data.worlds.new('w'); sc.world = w; w.color = (0.9, 0.9, 0.9)
    bpy.ops.wm.stl_import(filepath=os.path.join(src, f))
    o = bpy.context.selected_objects[0]
    bb = [o.matrix_world @ Vector(c) for c in o.bound_box]
    mn = Vector((min(v.x for v in bb), min(v.y for v in bb), min(v.z for v in bb)))
    mx = Vector((max(v.x for v in bb), max(v.y for v in bb), max(v.z for v in bb)))
    c = (mn + mx) / 2; R = (mx - mn).length / 2
    cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); sc.collection.objects.link(cam); sc.camera = cam
    cd.type = 'ORTHO'; cd.ortho_scale = R * 2.25; cd.clip_end = 10000; cd.clip_start = 0.1
    for tag, d in (('a', Vector((0.9, -1.2, 0.9))), ('b', Vector((-0.9, -1.1, -0.9))), ('c', Vector((-1.2, 0.8, 0.35)))):
        cam.location = c + d.normalized() * R * 4
        cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = os.path.join(out, f'{n}_{tag}.png')
        bpy.ops.render.render(write_still=True)
