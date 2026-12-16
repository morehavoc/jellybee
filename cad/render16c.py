import bpy as b,sys,mathutils as m
from pathlib import Path
o=Path(sys.argv[-1])
for bee in [False]:
 b.ops.wm.read_factory_settings(use_empty=True)
 s=b.context.scene
 s.render.engine='CYCLES';s.cycles.samples=6
 s.world=b.data.worlds.new('studio');s.world.color=(.4,.4,.4)
 parts={'bee_body_v2':(1,.55,.005),'bee_stripes_v2':(.008,.005,.004),'bee_wings_v2':(1,1,1)} if bee else {'deck':(.014,)*3,'shell':(.06,)*3,'diffuser_lemniscate':(1,)*3,'Gold_Tray':(1,.52,.045),'Pure_Channel':(1,.48,.13),'trim_dish':(1,.48,.13),'gold_spout_trim':(1,.52,.045),'gold_rim':(1,.52,.045),'trim_crown':(1,.48,.13),'cone':(1,.48,.13),'disc':(1,.48,.13)}
 for n,rgb in parts.items():
  b.ops.wm.stl_import(filepath=str(o/(n+'.stl')))
  obj=b.context.object
  mat=b.data.materials.new(n);mat.diffuse_color=(*rgb,1);mat.metallic=.6 if n in ('gold_rim','Gold_Tray','gold_spout_trim') else 0;mat.roughness=.32
  obj.data.materials.clear();obj.data.materials.append(mat);mat.use_nodes=True;node=mat.node_tree.nodes.get("Principled BSDF");node.inputs["Base Color"].default_value=(*rgb,1);node.inputs["Metallic"].default_value=mat.metallic
  if bee:b.ops.object.shade_smooth_by_angle()
 target=m.Vector((-1,0,300) if bee else (83,-48,29))
 for loc,power in [((-150,-160,280),1100000),((80,170,180),800000)]:
  b.ops.object.light_add(type='AREA',location=target+m.Vector(loc))
  l=b.context.object;l.data.energy=power;l.data.shape='DISK';l.data.size=160;l.rotation_euler=(target-l.location).to_track_quat('-Z','Y').to_euler()
 b.ops.object.camera_add(location=target+m.Vector((-98,-85,34) if bee else (310,-360,205)))
 c=s.camera=b.context.object;c.data.type='ORTHO';c.data.ortho_scale=48 if bee else 87;c.rotation_euler=(target-c.location).to_track_quat('-Z','Y').to_euler()
 s.render.resolution_x=s.render.resolution_y=600;s.render.film_transparent=bee
 s.render.filepath=str(o/('bee-v2.png' if bee else 'tray16c-detail.png'));b.ops.render.render(write_still=True)
