"""Build a self-contained 3D viewer page (model-viewer, GLBs embedded as data URIs; the file server sandboxes HTML, so
the page can't fetch the GLBs beside it).  python3 make_viewer.py <dir with jellybee.glb + jellybee-mechanism.glb>"""
import base64, os, sys
d = sys.argv[1]
uri = lambda f: 'data:model/gltf-binary;base64,' + base64.b64encode(open(os.path.join(d, f), 'rb').read()).decode()
t = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'viewer-template.html')).read()
t = t.replace('__FULL__', uri('jellybee.glb')).replace('__MECH__', uri('jellybee-mechanism.glb'))
open(os.path.join(d, 'viewer.html'), 'w').write(t)
print('wrote', os.path.join(d, 'viewer.html'), len(t) // 1024, 'KB')
