"""Replate the two approved 3MF meshes without retessellating. No machine profile."""
from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
from xml.etree import ElementTree as ET
out=Path(__file__).resolve().parents[2]/'files/jelly-bean-dispenser/cad/v0.6'
path='3D/3dmodel.model'
ns='http://schemas.microsoft.com/3dmanufacturing/core/2015/02'
ET.register_namespace('',ns)
tag=lambda k:'{'+ns+'}'+k
pos={'disc':(247,86),'cone':(247,178),'trim_crown':(116,177),'trim_dish':(116,55),'gold_cap_1':(60,50),'gold_cap_2':(60,66),'gold_cap_3':(60,82)}
root=ET.Element(tag('model'),unit='millimeter')
res=ET.SubElement(root,tag('resources'))
build=ET.SubElement(root,tag('build'))
boxes=[]
for fil,src in enumerate(('print-11-apricot','print-12-pure-apricot'),1):
    with ZipFile(out/(src+'.3mf')) as f:
        model=ET.fromstring(f.read(path))
    for o in model.iter(tag('object')):
        if 'name' not in o.attrib:continue
        n=o.get('name')
        vs=list(o.iter(tag('vertex')))
        bounds=[]
        for k,target in zip('xyz',(*pos[n],0)):
            vals=[float(v.get(k)) for v in vs]
            delta=target-(min(vals) if k=='z' else (min(vals)+max(vals))/2)
            for v,a in zip(vs,vals):v.set(k,str(a+delta))
            bounds.append((min(vals)+delta,max(vals)+delta))
        (x,X),(y,Y),(z,Z)=bounds
        assert 30<x<X<300 and 0<y<Y<320 and z==0 and (X<200 or Y<218)
        for a,A,b,B in boxes:assert max(x-A,a-X,y-B,b-Y)>6
        boxes.append((x,X,y,Y))
        num=str(len(boxes))
        o.attrib.clear()
        o.attrib.update(id=num,type='model',name='PURE APRICOT '+n.replace('gold_cap','crown_cap'))
        res.append(o)
        ET.SubElement(build,tag('item'),objectid=num)
        print(n,bounds)
assert len(boxes)==7
with ZipFile(out/'print-11-apricot.3mf') as src,ZipFile(out/'print-11-12-PURE.3mf','w',ZIP_DEFLATED) as dst:
    for n in src.namelist():
        dst.writestr(n,ET.tostring(root,encoding='utf-8',xml_declaration=True) if n==path else src.read(n))
