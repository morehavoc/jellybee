"""Send commands to the Jellybee bench firmware over USB serial and print what comes back.
  uv run --with pyserial python console.py cfg "r@8" "d 5@40"      (command@seconds-to-listen; default 2 s)
Port: JB_PORT or /dev/cu.usbmodem21101 (the XIAO on jaws-mini, 2026-12-08)."""
import os
import sys, time, serial
port = os.environ.get("JB_PORT", "/dev/cu.usbmodem21101")
cmds = sys.argv[1:]
s = serial.Serial(port, 115200, timeout=0.2)
time.sleep(0.3)
def rd(sec):
    t = time.time(); out = b""
    while time.time() - t < sec:
        out += s.read(4096)
    return out.decode(errors="replace")
print(rd(2.5), end="")
for c in cmds:
    wait = 2.0
    if "@" in c: c, w = c.split("@"); wait = float(w)
    s.write((c + "\n").encode()); print(f">>> {c}"); print(rd(wait), end="")
s.close()
