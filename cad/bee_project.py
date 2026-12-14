"""Build bee project with Bambu Studio CLI. See README."""
import sys, json, glob, os, re, subprocess, zipfile
app, d = sys.argv[1], os.path.abspath(sys.argv[2])
work = sys.argv[3] if len(sys.argv) > 3 else "/tmp/bs-work"; os.makedirs(work, exist_ok=True)
P = f"{app}/Contents/Resources/profiles/BBL"
PARTS=[("bee_body",1),("bee_stripes",2),("bee_wings",3)]
COLOURS=["#FFC600","#000000","#FFFFFF"]
EXTRA = {"process": {"enable_support": "1", "support_type": "tree(auto)", "support_on_build_plate_only": "1"}}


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
    p = f"{work}/{kind}.json"; json.dump(j, open(p, "w"), indent=1); return p


mach, proc, fil = flat("machine", "Bambu Lab H2C 0.4 nozzle"), flat("process", "0.12mm High Quality @BBL H2C"), flat("filament", "Bambu PLA Basic @BBL H2C")
import struct
for name,_ in PARTS:
    b=bytearray(open(f"{d}/{name}_v2.stl","rb").read())
    for off in range(84,len(b),50):
        for k in (20,32,44):
            struct.pack_into("<f",b,off+k,struct.unpack_from("<f",b,off+k)[0]-289)
    open(f"{work}/{name}.stl","wb").write(b)
objs = [{"path": f"{work}/{n}.stl", "count": 1, "filaments": [f], "assemble_index": [1], "subtype": "normal_part"}
        for n, f in PARTS]
json.dump({"plates": [{"plate_name": "", "need_arrange": True, "objects": objs}]}, open(f"{work}/asm.json", "w"))
raw = f"{work}/raw.3mf"
r = subprocess.run([f"{app}/Contents/MacOS/BambuStudio", "--datadir", f"{work}/datadir", "--debug", "2", "--load-settings",
                    f"{mach};{proc}", "--load-filaments", ";".join([fil] * 3), "--load-assemble-list", f"{work}/asm.json",
                    "--export-3mf", raw], cwd=work,capture_output=True, text=True)
assert r.returncode == 0 and os.path.exists(raw), r.stdout[-2000:]
zi = zipfile.ZipFile(raw); zo = zipfile.ZipFile(f"{d}/print-14b-bee-Bambu.3mf", "w", zipfile.ZIP_DEFLATED)
for it in zi.infolist():
    b = zi.read(it.filename)
    if it.filename in ("Metadata/plate_1.png","Metadata/plate_1_small.png"):
        b=open(f"{d}/bee-v2.png","rb").read()
    if it.filename == "Metadata/project_settings.config":
        j = json.loads(b); j["filament_colour"] = COLOURS
        j.update(extruder_nozzle_count=["1","2"],extruder_nozzle_diameter=["0.4"]*3,extruder_nozzle_volume_type=["Standard"]*3,filament_nozzle_map=["2","1","3"],filament_map=["2","1","2"],filament_map_2=["2","1","2"],extruder_nozzle_slot=["0","1","2"],extruder_nozzle_stats=["1"]*3)
        nn = len(j.get("nozzle_diameter", ["0.4"]))
        j["flush_volumes_matrix"]=["0","280","500","620","0","800","280","280","0"]*nn
        j["flush_multiplier"] = ["1"] * nn
        d2 = j.get("different_settings_to_system", [""]); d2[0] = "enable_support;support_on_build_plate_only;support_type"
        j["different_settings_to_system"] = d2
        b = json.dumps(j, indent=4).encode()
    if it.filename == "Metadata/model_settings.config":
        s = b.decode().replace('value="assemble_1"', 'value="Jellybee"')
        b = re.sub(r'value="(\w+)_1"', r'value="\1"', s).encode()
    zo.writestr(it.filename, b)
zo.close(); print("wrote", f"{d}/print-14b-bee-Bambu.3mf")
