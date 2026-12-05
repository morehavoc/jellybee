# Jellybee

A WiFi jelly bean dispenser: a bee-themed base under a glass bell jar that hands out an exact number of Jelly Belly
beans on command (web page, REST, MCP). A gift build. Private repo.

**Status:** CAD v0.4 is designed and simulated. The mechanism is being test-printed. Bench-test firmware exists; the real firmware does not yet.

## Layout
| Folder | What |
|---|---|
| `cad/` | The parametric model (build123d, Python) and its tools: `jellybee.py` (model), `motion_check.py`, `beansim.py` (Blender bean simulation), `render.py`, `diagrams.py`, `partshots.py`. See `cad/README.md`. |
| `out/v0.4/` | Current output: `jellybee_v0_4.step`, one STL per part, `PRINT.md` (parts, hardware, fits), `ASSEMBLY.md`, section and plan drawings, renders, `viewer.html`, `review/` (each part alone), `fixes/` (v0.3 vs v0.4), `sim/` (bean simulation results and videos). |
| `out/v0.1` … `out/v0.3` | Earlier versions, kept for history. |
| `firmware/` | Firmware for the XIAO ESP32-C6. `bench/` is the bench-test sketch (turn the disc, count beans over serial). |
| `wiring/` | Wiring diagrams; the pin map is in `docs/jellybee-wiring.md`. |
| `docs/` | Design notes and decisions, the parts list, the making-of log. |
| `design/` | The first concept sheets. |
| `media/` | Photos of parts being measured. |

## Build the model
```
cd cad
uv venv -p 3.12 .venv && uv pip install --python .venv/bin/python build123d
.venv/bin/python jellybee.py ../out/v0.4      # STLs + STEP + meta.json, prints the clash check
.venv/bin/python motion_check.py              # full-turn check of the moving parts
```
Renders and the bean simulation need Blender (`cad/README.md`).

This repo is a mirror. The working copy lives in the Shiver data tree and is pushed here by
`Loose/scripts/jellybee-repo/sync.sh`; change things there, not here.
