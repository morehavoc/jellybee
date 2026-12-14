"""Apply per-object seams to the combined H2C plate."""
from zipfile import ZipFile,ZIP_DEFLATED
from xml.etree import ElementTree as ET
from pathlib import Path
import sys
p=Path(sys.argv[1])
out=p/'Jellybee-gold-seams.3mf'
with ZipFile(p/'print-14-15-gold.3mf') as src, ZipFile(out,'w',ZIP_DEFLATED) as dst:
 for name in src.namelist():
  data=src.read(name)
  if name=='Metadata/model_settings.config':
   root=ET.fromstring(data)
   assert len(root.findall('object'))==3
   for obj in root.findall('object'):
    label=obj.find("metadata[@key='name']").get('value')
    mode={'Jellybee':'random','rim':'aligned','surround':'aligned'}[label]
    obj.insert(1,ET.Element('metadata',key='seam_position',value=mode))
   data=ET.tostring(root,encoding='utf-8',xml_declaration=True)
  dst.writestr(name,data)
with ZipFile(out.with_suffix('.zip'),'w',ZIP_DEFLATED) as z:z.write(out,out.name)
