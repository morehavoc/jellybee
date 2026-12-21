# Jellybee parts list (Amazon, checked 2026-11-29)

**Build update 2026-12-19** — Use 9 V from the trigger and 5.0 V from the buck. The 15 V references below are historical shopping notes.

Prices and stock were checked on Amazon on 2026-11-29 and will change. Nothing has been ordered.

## Electronics and mechanics
| Part | Listing | Price |
|---|---|---|
| Motor: NEMA 17, 40 mm, 45 Ncm (high torque; replaces the 17 Ncm pancake in v0.1) | [STEPPERONLINE 45Ncm 2A](https://www.amazon.com/dp/B00PNEQI7W) | $13.99 |
| Driver: TMC2209 (silent, UART, stall sensing), 2-pack | [BIGTREETECH TMC2209 V1.3](https://www.amazon.com/dp/B08SMDY3SQ) | $11.19 |
| USB-C PD trigger (set to 15 V), 5-pack | [USB-C PD trigger 9–20 V](https://www.amazon.com/dp/B0CPDRY45Q) | $8.99 |
| 15 V → 5 V buck (XIAO, LEDs, amp), 6-pack | [MP1584EN mini buck](https://www.amazon.com/dp/B0DC3N7PMY) | $7.39 |
| Side-emitting addressable LED tape (wraps a printed ring and shines up into the tube wall) | [SK6812 4020 side-emitting, 60/m, 5 V, 1 m](https://www.amazon.com/dp/B0H6P23CG5) | $14.99 |
| IR break-beam (counts beans) | [Treedix 5 mm break-beam](https://www.amazon.com/dp/B09V76Z4CB) | $7.99 |
| I2S amp for the chime, 2-pack | [MAX98357A](https://www.amazon.com/dp/B0DPJRLMDJ) | $6.88 |
| Speaker, 40 mm 3 W 4 Ω, 2-pack | [Gikfun 40 mm](https://www.amazon.com/dp/B01LN8ONG4) | $8.99 |
| Clear acrylic tube, 100 mm OD x 2 mm wall x 395 mm, 2 pcs (cut to about 150 mm) | [PMMA tube 4 in](https://www.amazon.com/dp/B0G6JFK4WL) | $27.99 |
| 5 mm x 100 mm steel shafts, 5-pack (file a flat for the set screws) | [uxcell 5 mm rod](https://www.amazon.com/dp/B01B27MJC6) | $7.29 |
| 5–5 mm rigid coupler, 6-pack | [rigid coupler](https://www.amazon.com/dp/B0GD58SG85) | $7.39 |
| 625-2RS bearings, 10-pack | [625-2RS 5x16x5](https://www.amazon.com/dp/B07X8PK5HW) | $6.39 |
| Brass rod for the bee's wire, 1/16 in | [K&S brass rod](https://www.amazon.com/dp/B009YO48LK) | $6.60 |
| USB-C charger that does 15 V (30 W), goes in the gift box | [Anker Nano 30 W](https://www.amazon.com/dp/B0B2MM1W65) | $12.99 |
| USB-C to USB-C cable, right angle (hugs the back of the base), 6 ft, 240 W, 2-pack | [Anker right-angle USB-C](https://www.amazon.com/dp/B0CFZPSPBY) | $12.79 |
| M3 heat-set inserts + screws | [361-pc M3 insert kit](https://www.amazon.com/dp/B0G8JLX1HR) | $13.98 |
| Jelly Belly, 49 flavors, 2 lb (fills the tube, plus some to measure and test) | [Jelly Belly 2 lb](https://www.amazon.com/dp/B000FDOSN2) | $30.98 |
| Optional: real solid brass bowl for the dish (4 in; the design would grow to fit) | [solid brass bowl](https://www.amazon.com/dp/B0H8HRH7NN) | $28.55 |

Total about $194 without the bowl, about $223 with it.
Not from Amazon: the figure-eight LED board, made by JLCPCB from a KiCad design (about $20–30 shipped, order by about
Dec 5). Assumed on hand: the XIAO ESP32-C6, wire, JST leads, perfboard and a soldering iron.

## Filament (for his Bambu H2C)
His call (2026-11-29): buy filament from the Bambu store in his weekend order, PETG Basic for the PETG parts.
- PETG Basic (https://us.store.bambulab.com/products/petg-basic, $13.99 MSRP, mix-and-match bulk discounts):
  **Yellow (30402)** for the bean-contact parts and the bee's body, **Black (30105)** for the bee's stripes, and
  **White (30106)** for the light diffusers (thin white walls diffuse more evenly than clear). PETG Basic has no
  translucent colours; that's the separate PETG Translucent line.
- Also in that order: PLA Matte Charcoal (base) and PLA Silk+ Gold (trim).

Earlier Amazon picks, kept for reference:
| What it's for | Filament | Price |
|---|---|---|
| Base shell, deck, bottom plate | [Bambu PLA Matte Charcoal](https://www.amazon.com/dp/B0CDH4H4WP) | $20.99 |
| Brass-look trim: plinth band, collar, chute, dish | [Bambu PLA Silk+ Gold](https://www.amazon.com/dp/B0GJJ6K617) | $25.89 |
| Parts that touch beans (disc, cone, agitator, guard), the bee's body | [Polymaker PETG Yellow](https://www.amazon.com/dp/B0FG3KMXJK) | $14.99 |
| Figure-eight diffuser and LED ring diffuser (frosted when printed) | [Bambu PETG Translucent Clear](https://www.amazon.com/dp/B0FRQ9VX2K) | $21.60 |
| Optional: real-metal look for the trim (60% brass, polishable) | [Protopasta Brass-filled PLA, 500 g](https://www.amazon.com/dp/B07CLL98V3) | $49.99 |

The bee's black stripes can be any black he has. Parts that touch beans are PETG because it is the better food-contact
plastic and wears less.

## Update 2026-11-29: use PLA Pure for everything the beans touch
Bambu PLA Pure ($12.99, https://us.store.bambulab.com/products/pla-pure) has every ingredient, pigments included,
certified to EU 10/2011, the food-contact regulation. That's Bambu's claim, and it covers the filament, not the printed
parts. Colours: Pure White, Absolute Black, Apricot, Milky Pink, Baby Blue (no yellow).
- Bean path in PLA Pure: disc, cone, agitator and guard in **Apricot** (closest to honey); deck and chute in
  **Absolute Black**. Dish: the real brass bowl, or PLA Pure.
- PETG Basic is now only for parts beans don't touch: Yellow and Black for the bee, White for the diffusers.
- Silk+ Gold only on the outside trim (plinth band, collar), not the chute.

## Update 2026-11-29: no PETG at all
His call: PLA instead of PETG. The bee is printed in PLA Basic Yellow and Black, the diffusers in PLA Basic White
(or Matte Ivory White). Keep the LEDs a few mm from the diffuser and don't run them at full white for long (PLA
softens around 55 °C). The bean path stays PLA Pure.

## Power: confirmed 2026-11-29
9 V or higher over USB-C PD (his call). We'll test with the real parts when they arrive.

## Ordered 2026-11-29
He ordered the parts on Amazon and the filament from Bambu. The Amazon confirmation lists 13 items arriving Tue Dec 1, and
one item each on Dec 5 and Dec 7. The Bambu order confirmation wasn't in his mail yet.

## Update 2026-12-04: motor drivers delayed, replacement listing
The 2-pack ordered on 11-29 (B08SMDY3SQ) is delayed; Amazon now shows Dec 16-21 for that listing. Same part, in stock,
sold by BIGTREETECH, Prime delivery next day when checked 2026-12-04 20:52 PT (not signed in, so the date is Amazon's
general estimate): [1 pc, $9.99](https://www.amazon.com/dp/B07ZPV4HFP) or [4 pcs, $22.99](https://www.amazon.com/dp/B07ZPYKL46).
Not ordered; his call.
He ordered the 4-pack (B07ZPYKL46, $22.99) on 2026-12-04; due 12-05. Budget: YouTube category in YNAB.

## Checkout audit 2026-12-12, v0.6
SN74AHCT125N five-pack with sockets in cart, checkout unconfirmed. One needed. Verify buck and amp in hand. One 50 × 70 mm perfboard, 2.54 mm pitch, 46 × 66 mounting centres assumed. Two matched 3-wire LED leads, removable power link, headers, wire, heat shrink, solder and hot glue. Check white PLA. Existing black is sufficient for stripes.
Allow 100 µF ≥16 V for VM, 1000 µF ≥10 V for LEDs, two 100 nF ceramics, one extra 330–470 Ω, two 10 kΩ and one 100 kΩ including optional voltage sensing. Reuse beam resistors and UART resistor. 31 pixels. Count 16 M3×4 inserts, 13 M3×10 or ×12, six M3×8, one M3×6. Reserve 167 mm of 1/16 inch brass for the bee and 165 mm acrylic tube.

### After coupon 8
JST connectors and 1000 µF 50 V electrolytics on hand. One on VM, separate one at LED input if it fits. 100 nF ceramic still needed at buffer. Missing isolated-pad board. Candidate Amazon packs B0DQBXGP88 (50 × 70 FR4, 2.54 pitch, corner-hole spacing to verify), B0G49C758F (104 ceramic), B0BTP88DZN (ALLECIN 25 values, includes 330 Ω, 1 kΩ, 10 kΩ and 100 kΩ). Amazon US browser check 2026-12-12 showed all three in stock. Corner hole centres unverified.
- Dec 12 checkout confirmed for perfboards, ALLECIN kit and 104 capacitors, expected Dec 14. Buffer previously in cart, assumed included pending receipt.
