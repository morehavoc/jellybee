"""Group the registered colour meshes as one assembly per plate."""
from pathlib import Path
import struct,collections,zipfile,xml.etree.ElementTree as E
out=Path(__file__).resolve().parents[2]/'files/jelly-bean-dispenser/cad/v0.6'
def plate(file,title,items):
    root=E.Element('model',unit='millimeter',xmlns='http://schemas.microsoft.com/3dmanufacturing/core/2015/02')
    res=E.SubElement(root,'resources')
    cfg=E.Element('config')
    obj=E.SubElement(res,'object',id='1',type='model',name=title)
    info=E.SubElement(cfg,'object',id='1',instances_count='1')
    E.SubElement(info,'metadata',type='object',key='name',value=title)
    mesh=E.SubElement(obj,'mesh')
    vs=E.SubElement(mesh,'vertices')
    ts=E.SubElement(mesh,'triangles')
    coords=[]
    for i,(name,label) in enumerate(items,1):
        raw=(out/(name+'.stl')).read_bytes()
        verts={}
        tris=[]
        edges=collections.Counter()
        for row in struct.iter_unpack('<12fH',raw[84:]):
            t=[verts.setdefault(row[j:j+3],len(verts)) for j in (3,6,9)]
            if len(set(t))<3:continue
            tris.append(t)
            edges.update(zip(t,t[1:]+t[:1]))
        print(name,len(tris),sum(v!=1 or edges[b,a]!=1 for (a,b),v in edges.items()))
        offset=len(coords)
        vol=E.SubElement(info,'volume',firstid=str(len(ts)),lastid=str(len(ts)+len(tris)-1))
        for key,value in [('name',label),('volume_type','ModelPart'),('extruder',str(i))]:
            E.SubElement(vol,'metadata',type='volume',key=key,value=value)
        coords.extend(verts)
        for x,y,z in verts:E.SubElement(vs,'vertex',x=str(x),y=str(y),z=str(z))
        for a,b,c in tris:E.SubElement(ts,'triangle',v1=str(offset+a),v2=str(offset+b),v3=str(offset+c))
    parent='1'
    x,y,z=zip(*coords)
    min_x,max_x,min_y,max_y,min_z=min(x),max(x),min(y),max(y),min(z)
    for v,(a,b,c) in zip(vs,coords):
        v.attrib.update(x=str(a+165-(min_x+max_x)/2),y=str(b+160-(min_y+max_y)/2),z=str(c-min_z))
    tr="1 0 0 0 1 0 0 0 1 0 0 0"
    print(max(x)-min(x),max(y)-min(y),max(z)-min(z))
    E.SubElement(E.SubElement(root,'build'),'item',objectid=parent,transform=tr)
    with zipfile.ZipFile(out/'print-11-apricot.3mf') as src,zipfile.ZipFile(out/(file+'.3mf'),'w',zipfile.ZIP_DEFLATED) as dst:
        dst.writestr('Metadata/Slic3r_PE_model.config',E.tostring(cfg,encoding='utf-8',xml_declaration=True))
        for n in src.namelist():
            dst.writestr(n,E.tostring(root,encoding='utf-8',xml_declaration=True) if n=='3D/3dmodel.model' else src.read(n))
plate('print-13-shell','Jellybee shell',[('shell','CHARCOAL shell'),('diffuser_lemniscate','WHITE figure eight')])
plate('print-14-bee','Jellybee bee',[('bee_body','YELLOW body'),('bee_stripes','BLACK head and stripes'),('bee_wings','WHITE wings')])
