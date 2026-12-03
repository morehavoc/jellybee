# Jellybee: making-of collection

For the gift-box booklet (a 12–16 page zine with API docs at the back), plus a newsletter issue and maybe a YouTube
video (his call, 2026-12-02). Thread t-770afzny. Collect as we go; lay it out once the build is done.

Media drop: Loose/files/jelly-bean-dispenser/media/ (photos and clips; name them `YYYY-MM-DD-what.jpg`).
Photos sent into the thread count too; copy them here.

## Story so far (dates and beats)
- **2026-11-28, the ask.** A Christmas gift for Danny and Bethany: a Wi-Fi jelly bean dispenser that any app or AI
  can reward you with. He'd tried before and failed because beans vary in size.
- **The fix for accuracy.** One brand only (Jelly Belly), plus counting what actually falls through an IR break-beam
  (closed loop), so a missed or double pocket doesn't matter.
- **The hook.** Danny asked for exactly this on the Beeminder forum in Oct 2013: "dispense a jellybean with probability
  1/3" and a "pleasant pavlovian bell" (forum.beeminder.com/t/automated-positive-reinforcement/1460). Someone built a
  cardboard prototype then, but nobody built the real machine. Bethany asked Christopher to build one long ago; "I just
  wasn't good enough but I am now."
- **Concepts.** Apothecary, Clockwork and Specimen (his vibe), then "Jellybee" aimed at Danny: the Beeminder bee, the
  infinibee figure eight, the bell jar.
- **Decisions that shaped it.**
  - No physical bell: they'd tried a solenoid before and couldn't make it quiet. A sampled chime instead.
  - USB-C power at 9 V (works with almost any charger).
  - Danny will fill it to the top, so beans live in an inner acrylic tube, the bee is the fill mark, and a baffle cone
    takes the weight.
  - Everything the beans touch is PLA Pure (food-contact ingredients).
  - The webhook doubles as a Beeminder goal.
  - Fairy-string LEDs glued behind a printed figure eight instead of a custom board.
  - "Keep it simple" twice: no bee lights, one webhook setting.
- **Design tools.** Parametric CAD (build123d), a clash check that caught the motor hitting the chute, Blender renders,
  section drawings cut from the model, an AR model on his phone.
- **2026-11-29.** Jar measured (190 mm straight inside, a 117.5/132 mm slot in its wooden base). Parts ordered from
  Amazon and the filament from Bambu.
- **2026-12-01/02.** Parts arriving: stepper, charger, acrylic tube, break-beam...

## Assets already made (in Loose/files/jelly-bean-dispenser/)
- concepts.png (three early looks), concept-danny.png (Jellybee concept)
- cad/v0.1/render-hero.png, render-front.png, render-inside.png, section-AA.png, plan-disc.png, viewer.html, jellybee.usdz
- cad/v0.2/ renders, section/plan diagrams, viewer.html, PRINT.md (2026-12-02)

## Shot list (photos and video)
- [ ] Unboxing the parts pile; the bell jar on its wooden base
- [x] Measuring Jelly Bellies with calipers (close-up): action-cam video recorded 2026-12-02; photo bean-01 in media/
- [ ] The first print coming off the H2C (disc, base, the figure eight in white)
- [ ] Timelapse of the base print
- [ ] Gluing the fairy LEDs into the figure-eight divots; the first glow
- [ ] Bench test: motor + disc + break-beam counting beans (slow motion of a bean dropping)
- [ ] The first wrong count or jam, and the fix (good story)
- [ ] Filling the tube "to the bee"
- [ ] An AI dispensing a reward over MCP (screen + machine in one shot)
- [ ] The Beeminder datapoint appearing
- [ ] Final beauty shots: dark room, glow, the beans in the jar
- [ ] Gift moment (if they're up for it)

## Booklet outline (draft)
1. Cover: Jellybee
2. The 2013 forum post
3. Why it's hard: jelly beans aren't all the same
4. Sketches and concepts
5. How it works (section drawing)
6. The metering disc (plan drawing)
7. Decisions: no bell, PLA Pure, USB-C, keep it simple
8. Build photos
9–10. How to talk to your Jellybee: web page, REST, MCP tools, the webhook / Beeminder goal format, reward odds
11. Care: refill, cleaning, what the lights mean
12. Credits

## Newsletter / YouTube angles
- "The machine Danny asked for in 2013"
- Closed-loop counting beats precision mechanics
- Designing a gift with an AI collaborator (CAD, renders and decisions in one thread)
- **2026-12-02, his review of v0.3 and the simulation.** He spotted the flimsy guard, stray notches on the pockets and a
  ledge in the chute, and asked for a frame that runs without the shell. v0.4 fixed those, and a Blender bean
  simulation then found three more faults (guard too narrow, a chamfer that wedged beans, a pocket long enough for two
  small beans): double drops went from about 4 pockets in 10 to about 1 in 9. Before/after sheets in
  cad/v0.4/fixes/, cutaway videos in cad/v0.4/sim/. He asked for the speaker grille to be a hexagon of little hexagons.
