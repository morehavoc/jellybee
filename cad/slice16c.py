"""Build bee project with Bambu Studio CLI. See README."""
import sys, json, glob, os, re, subprocess, zipfile
app, d = sys.argv[1], os.path.abspath(sys.argv[2])
work = sys.argv[3] if len(sys.argv) > 3 else "/tmp/bs-work"; os.makedirs(work, exist_ok=True)
P = f"{app}/Contents/Resources/profiles/BBL"
PARTS=[("bee_body",1),("bee_stripes",2),("bee_wings",3)]
COLOURS=["#FFC600","#000000","#FFFFFF"]
EXTRA={"process":{"wall_loops":"3","enable_support":"0","seam_position":"aligned"}}


def flat(kind, name):
    idx = {}
    for f in glob.glob(f"{P}/{kind}/*.json"):
        j = json.load(open(f)); idx[j.get("name")] = j
    def res(n):
        j = idx[n]; out = res(j["inherits"]) if j.get("inherits") else {}
        for inc in j.get("include") or []:
            out.update({k: v for k, v in res(inc).items() if k not in ("name", "type", "instantiation", "setting_id")})
        out.update(j); return out
    j = res(name); j["inherits"] = ""; j.pop("include", None); j["from"] = "system"; j.update(EXTRA.get(kind, {}))
    p = f"{work}/{kind}{len(glob.glob(work+'/*.json'))}.json"; json.dump(j, open(p, "w"), indent=1); return p


mach,proc,fil=flat('machine','Bambu Lab H2C 0.4 nozzle'),flat('process','0.20mm Standard @BBL H2C'),flat('filament','Bambu PLA Pure @BBL H2C')
cmd=[app+'/Contents/MacOS/BambuStudio','--datadir',work+'/datadir']
gold=flat('filament','Bambu PLA Silk+ @BBL H2C 0.4 nozzle')
objs=[dict(path=d+'/'+name+'.stl',count=1,filaments=[i],assemble_index=[1],subtype='normal_part') for i,name in enumerate(['Gold_Tray','Pure_Channel'],1)]
json.dump(dict(plates=[dict(plate_name='Jellybee 16c',need_arrange=True,objects=objs)]),open(work+'/asm.json','w'))
subprocess.run(cmd+['--load-settings',mach+';'+proc,'--load-filaments',gold+';'+fil,'--load-assemble-list',work+'/asm.json','--export-3mf',work+'/raw.3mf'],check=True,cwd=work)
with zipfile.ZipFile(work+'/raw.3mf') as src,zipfile.ZipFile(d+'/Jellybee-16c.3mf','w',8) as dest:
 for n in src.namelist():
    b=src.read(n)
    if n=='Metadata/project_settings.config':
        # Gold exterior, Pure channel.
        j=json.loads(b);j['filament_colour']=['#D8A535','#FFB77C'];j['different_settings_to_system'][0]='wall_loops;seam_position;enable_support'
        j.update(extruder_nozzle_count=["1","1"],extruder_nozzle_diameter=["0.4"]*2,extruder_nozzle_volume_type=["Standard"]*2,filament_nozzle_map=["1","2"],filament_map=["1","2"],filament_map_2=["1","2"],extruder_nozzle_slot=["0","1"])
        j["flush_volumes_matrix"]=["0","350","350","0"]*len(j["nozzle_diameter"])
        j["flush_multiplier"]=["1"]*len(j["nozzle_diameter"])
        b=json.dumps(j).encode()
    dest.writestr(n,b)
subprocess.run(cmd+['--slice','1','--outputdir',work,d+'/Jellybee-16c.3mf'],check=True,cwd=work)
