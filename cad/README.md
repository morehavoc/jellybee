# jellybee-cad

A parametric CAD model of the Jellybee jelly bean dispenser, a Christmas gift for Danny and Bethany (thread t-770afzny).
No schedule runs it; it is a design tool.

- `jellybee.py`: build123d model (v0.4; the output folder defaults to `cad/<VERSION>`). Env switches for experiments: `JB_LEADIN`, `JB_GUARD_CHAMFER`, `JB_POCKET_CLR`, `JB_GUARD_HALF`, `JB_DISC_T`. Writes one STL per part, an assembly STEP that opens in Fusion 360, and `meta.json`
  to `Loose/files/jelly-bean-dispenser/cad/<version>/`. Every size is in `P` at the top. The jar and bean sizes there
  are estimates until he measures them.
- `render.py`: Blender (Cycles) renders of an STL set: `blender -b -P render.py -- <stl_dir> <out.png> hero|front|inside|top [W H] [samples]`.
  The beans are generated in Blender for looks only. The `inside` view hides the shell, jar and tube.

Setup: `uv venv -p 3.12 .venv && uv pip install --python .venv/bin/python build123d`; Blender via `brew install --cask blender`.
Part-name prefixes set the render colours: `trim_` is brass, `glass_` is glass, `pcb_` are board placeholders.

More outputs:
- `render.py ... glb|glbmech|usdz`: export the scene (with beans) as GLB (the whole thing or the mechanism only) or
  USDZ (opens in iPhone Quick Look and AR).
- `make_viewer.py <dir>`: a self-contained `viewer.html` (model-viewer, with the GLBs embedded because the file server
  sandboxes HTML and won't let a page fetch the files beside it).
- `diagrams.py <dir>`: `section-AA.svg` and `plan-disc.svg`, cut from the CAD itself with labelled callouts. Turn them
  into PNGs with headless Chrome.
- `ASSEMBLY.md` and `PRINT.md` (orientation, fits, checked vs not) are written by hand per version; update them with the model.

Checks and review (added for v0.4):
- `motion_check.py [step_deg]`: turns everything on the shaft a full turn against every fixed part; prints overlaps and
  the smallest gaps; writes `motion-check.json` beside the STLs.
- `partshots.py`: `blender -b -P partshots.py -- <stl_dir> <out_dir> [part...]`: three plain views of each part, for
  looking at every part alone before sending anything. `closeup.py`: one large view of one or more STLs.
- `beansim.py`: `blender -b -P beansim.py -- <stl_dir> <out_dir> [beans] [seconds] [deg_per_s] [seed] [render 0/1] [tag]`:
  rigid-body bean simulation from the STLs; writes `<tag>.json` (beans per pocket, where each bean ended, beans forced
  under the guard) and frames when rendering (join with ffmpeg). About 10 minutes for 150 beans x 8 s.
- Rule from him (2026-12-02): render and look at each part before reporting.
- `checks.py`: pre-print checks from the model (insert walls, screw lengths, tool access, assembly sweeps, overhangs per
  print orientation, bean gaps); prints a report and writes `checks.json`. `jellybee.py` also writes `test_coupon.stl`.
- `make_3mf.py`: plate-ready 3MF files (several objects in one file, laid flat), e.g. `print-1-fit-test.3mf`. He wants one
  3MF per print job that he can load and send (2026-12-03).
- Fit rule learned from the coupon (2026-12-04): on his H2C small round holes print about 0.18 mm under size; his +0.1 rule
  holds for the 16 mm bearing seat, but a small bore that must slide gets +0.3 over the measured part (`ROD_BORE`).
- `pack_plate.py`: packs parts onto one bed by their true outlines (shapely) and writes one 3MF plus a layout picture. He wants
  the fewest plates possible: pack by shape and rotation before saying parts need two plates (2026-12-04).
- `filament.sh <stl_dir>`: filament per part in grams from real slices (PrusaSlicer command line, generic 0.2 mm / 15% profile).
- make_3mf.py also emits print-7-usbc-cradle-coupon.3mf (2026-12-12): tray-floor + PD cradle slice and shell-wall slice with the USB-C opening, cut from the real solids, for fitting the actual trigger board before the tray print.
Run .venv/bin/python usb_coupon.py for the standalone v0.6 USB test in out/v0.6 (21 × 26.32 × 13 mm, flat, no supports). Main assembly is v0.6.
Print 9 supersedes 8 for the optional USB lip check. Run .venv/bin/python usb_coupon.py. The full assembly is v0.6.
Run .venv/bin/python production.py for v0.6 plates 10–12, geometry only. Load the objects together preserving placement. Black and Apricot run without supports. Gold requires build plate supports under the crown guard. Review the slicer preview before printing.
Run python3 combine.py after production.py to combine 11 and 12. Preserve placement. Assign APRICOT and GOLD names to their filaments in Studio. Use layer order and build plate supports for crown only. Rear right is open for the prime tower.

## Correction 2026-12-12
Use print-11-12-PURE.3mf for the entire combined plate in PLA Pure Apricot. Disregard earlier GOLD labels and the old gold plate. Crown includes the guard. Dish receives beans. Tray incorporates the spout, so use PLA Pure there too unless redesigned.
Run python3 exterior.py after generating the v0.6 STLs. Plates 13 and 14 each use one multipart object. Check colour mapping in Studio. If flattened, import the matching STLs together as parts of one object, preserving alignment. Use supports for both. Keep the bee socket clear.

## Bee 14b and removable rim 15
Run .venv/bin/python finishing.py, then blender -b -P detail_render.py -- <absolute output dir>, then python3 bee_project.py <BambuStudio.app> <absolute output dir> <absolute scratch dir under files>. Tested with Bambu Studio 02.09.02.65 CLI. Zip the project with the three bee_*_v2.stl files. Open as project. Map yellow body, black features and white wings/highlights to actual PLA slots and recalculate flushing. Slice locally using installed nozzles. CLI test used all three filaments but GCodeProcessor flagged T1001, T65535 and T65279. No pre-sliced file supplied. 1.95 mm socket for 1/16 inch brass. The separate gold trim seats on the top without deck caps. Print face down as supplied at 0.2 mm without supports. Both are optional alternatives to parts in the main STEP.
Run .venv/bin/python spout_trim.py after finishing.py for plate 15b, then blender -b -P spout_render.py -- <absolute output dir>. Print the gold rim and surround together, 0.2 mm, three walls, no supports. Dry-fit with tray first. Centre the arch over the exit with its lower ends 3 mm above the tray rim. Secure the flat back to the shell only.
Run gold_project.py with the same arguments as bee_project.py after spout_trim.py. Open print-14-15-gold.3mf as a project and slice locally with Silk+ Gold, black and white.
After gold_project.py run python3 gold_seams.py <output directory> to make Jellybee-gold-seams.zip. Open as project and slice locally.
Run .venv/bin/python tray16.py <v0.6 output directory> with the existing assembly STEP, then python3 slice16.py <BambuStudio.app> <output directory> <absolute scratch directory>. Slice locally before printing.
For 16b run tray16b.py and slice16b.py with the same arguments as plate 16, then blender -b -P render16b.py -- <output directory>. Gold through 10 mm, Pure above.
For 16c run tray16c.py and slice16c.py as for 16b, then blender -b -P render16c.py -- <output directory>. Only the inner trough uses Pure.
