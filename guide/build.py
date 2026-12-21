# Jellybee bench build guide, revision J (optimized point-to-point layout).
# Run: .venv/bin/python build.py  -> ../../files/jelly-bean-dispenser/wiring/Jellybee-build.pdf + Jellybee-cuts.csv
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor as C
from pathlib import Path
import math, csv

o = Path(__file__).resolve().parent / '../../files/jelly-bean-dispenser/wiring'
c = Canvas(str(o / 'Jellybee-build.pdf'), pagesize=(1100, 770))
c.setTitle('Jellybee | Bench build, revision J')
ink = '#102A38'; teal = '#007568'; gold = '#FFCF63'; red = '#B93238'; blue = '#2159BA'
vio = '#7941A5'; orange = '#AD5015'; white = '#FFFFFF'; silver = '#8C969C'; green = '#446117'
PAGES = 10

def box(x, y, w, h, col, r=6):
    c.setFillColor(C(col)); c.roundRect(x, y, w, h, r, fill=1, stroke=0)
def t(x, y, s, n=14, col=ink, mid=False, bold=True):
    c.setFont('Helvetica-Bold' if bold else 'Helvetica', n); c.setFillColor(C(col))
    (c.drawCentredString if mid else c.drawString)(x, y, s)
def dot(x, y, r, col):
    c.setFillColor(C(col)); c.circle(x, y, r, fill=1, stroke=0)
def line(a, b, col, w=3):
    c.setStrokeColor(C(col)); c.setLineWidth(w); c.setLineCap(1); c.line(*a, *b)
def page(i, title, sub):
    box(0, 0, 1100, 770, '#F6F5F0', 0)
    t(32, 735, 'JELLYBEE     /     BENCH BUILD     /     REVISION J     /     XIAO ESP32-C6', 13, teal)
    t(1060, 735, f'{i}/{PAGES}', 14)
    t(32, 688, title, 34); t(32, 659, sub, 15, bold=False); line((32, 632), (1068, 632), ink, 1)
def tr(x, y, s, n=14, col=ink):
    c.setFont('Helvetica-Bold', n); c.setFillColor(C(col)); c.drawRightString(x, y, s)
def card(y, title, *lines, col=teal, x=790):
    t(x, y, title, 16, col)
    for j, s in enumerate(lines): t(x, y - 21 - j * 17, s, 12.5, bold=False)
    return y - 21 - len(lines) * 17 - 16

rev = False
def pos(k):
    a = ord(k[0]) - 65
    return (101 + 25 * (23 - a if rev else a), 102 + 25 * (int(k[1:]) - 1))
def dist(a, b):
    (x1, y1), (x2, y2) = pos(a), pos(b); return math.hypot(x2 - x1, y2 - y1) / 25 * 2.54

def board(back):
    global rev
    rev = back
    box(46, 72, 685, 485, '#D5E4E0' if back else '#14584E', 12)
    for x in [66, 711]:
        for y in [90, 539]: dot(x, y, 12, ink); dot(x, y, 9, white)
    for a in 'ABCDEFGHIJKLMNOPQRSTUVWX':
        x = pos(a + '1')[0]
        for y in [49, 569]: t(x, y, a, 14, ink, True)
        for i in range(1, 19):
            x, y = pos(a + str(i)); dot(x, y, 6, '#ABC2BC' if back else '#8DAE9F'); dot(x, y, 3, white if back else '#07372F')
    for i in range(1, 19):
        y = pos('A' + str(i))[1]
        for x in [28, 750]: t(x, y - 5, '%02d' % i, 13, ink, True)
    t(389, 603, 'XIAO USB AT TOP    /    USE GUIDE COORDINATES', 14, teal, True)
    if not back: t(389, 17, 'COMPONENT SIDE  /  A at left, X at right', 13, ink, True)

# ---------------------------------------------------------------- the layout
# Driver turned 180 degrees so its logic pins face the XIAO's D3-D6 side.
DRV_SIG = dict(zip(['G16', 'G15', 'G14', 'G13', 'G12', 'G11', 'G10', 'G9'], ['DIR', 'STEP', 'CLK', 'TX', 'RX', 'MS2', 'MS1', 'EN']))
DRV_PWR = dict(zip(['A16', 'A15', 'A14', 'A13', 'A12', 'A11', 'A10', 'A9'], ['GND', 'VIO', 'B2', 'B1', 'A1', 'A2', 'GND', 'VM']))
XL = dict(zip(['J18', 'J17', 'J16', 'J15', 'J14', 'J13', 'J12'], ['D0', 'D1', 'D2', 'D3', 'D4', 'D5', 'D6']))
XR = dict(zip(['P18', 'P17', 'P16', 'P15', 'P14', 'P13', 'P12'], ['5V', 'GND', '3V3', 'D10', 'D9', 'D8', 'D7']))
AMP = dict(zip(['R14', 'R13', 'R12', 'R11', 'R10', 'R9', 'R8'], ['LRC', 'BCLK', 'DIN', 'GAIN', 'SD', 'GND', 'VIN']))
DIPL = dict(zip(['I8', 'I7', 'I6', 'I5', 'I4', 'I3', 'I2'], ['1', '2', '3', '4', '5', '6', '7']))
DIPR = dict(zip(['L8', 'L7', 'L6', 'L5', 'L4', 'L3', 'L2'], ['14', '13', '12', '11', '10', '9', '8']))
PINS = {}

PINS.update({'Q18':'J','R18':'J'})
# Resistors, capacitor and J; on the underside each lead bends onto the pin beside it.
PARTS = [  # (hole a, hole b, name, value, lead a laps onto, lead b laps onto)
    ('H11', 'K11', 'R3', '1k', 'G12', 'J12'),
    ('H7', 'H10', 'R4', '10k', 'I7', 'I9'),
    ('M8', 'M9', 'C1', '100n', 'L8', None),   # M9 sits on the ground bus
]
# Bare tinned wire on the underside, soldered at every listed hole.
BARE = [  # (id, holes along the run, net, note)
    ('B1', ['I9', 'R9'], 'GND', 'Ground bus, row 9, I9 to R9'),
    ('B2', ['L6', 'L8'], '5V', '5 V bus on DIP pins 12 to 14'),
    ('B3', ['L7', 'R7', 'R8'], '5V', '5 V bus, row 7, ends on amp VIN'),
    ('B4', ['I4', 'I5'], 'GND', 'Ground on DIP pins 4 and 5'),
]
# Adjacent holes joined with a blob or a lead bent across.
BRIDGES = [('I8', 'I9'), ('P18','Q18'), ('L3','L4')]
# Insulated jumpers. (id, from, to, what)
JUMP_PWR = [
    ('W1', 'P17', 'P9', 'XIAO GND to ground bus'),
    ('W2', 'A10', 'K9', 'Driver GND to ground bus'),
    ('W3', 'I5', 'J9', 'DIP ground group to bus'),
    ('W4', 'Q7', 'R18', '5 V bus to J'),
    ('W5', 'P16', 'A15', '3V3 to driver VIO'),
    ('W14', 'L6', 'L4', '5 V across pin 11, insulated'),
    ('W15', 'I4', 'I2', 'GND across pin 6, insulated'),
]
JUMP_DRV = [
    ('W6', 'J13', 'G16', 'D5 to DIR'),
    ('W7', 'J14', 'G15', 'D4 to STEP'),
    ('W8', 'J15', 'G9', 'D3 to EN'),
    ('W9', 'P12', 'G12', 'D7 to RX'),
    ('W10', 'J16', 'I7', 'D2 to DIP pin 2'),
]
JUMP_AMP = [
    ('W11', 'P13', 'R13', 'D8 to BCLK'),
    ('W12', 'P14', 'R14', 'D9 to LRC'),
    ('W13', 'P15', 'R12', 'D10 to DIN'),
]
# External leads: (code, hole, bend onto, what, colour)
EXT = [
    ('9V', 'A9', None, '9 V + (driver VM)', orange),
    ('9-', 'A10', None, '9 V return (driver GND)', ink),
    ('A2', 'A11', None, 'motor black', ink),
    ('A1', 'A12', None, 'motor green', green),
    ('B1', 'A13', None, 'motor blue', blue),
    ('B2', 'A14', None, 'motor red', red),
    ('5+', 'N6', 'N7', 'buck OUT+', red),
    ('5-', 'N10', 'N9', 'buck OUT-', ink),
    ('L+', 'P6', 'P7', 'LED +5 V', red),
    ('L-', 'O10', 'O9', 'LED ground', ink),
    ('LD', 'H6', 'I6', 'LED data (330 ohm at first LED)', teal),
    ('BW', 'I17', 'J17', 'beam receiver white', blue),
    ('BR', 'Q16', 'P16', 'beam red pair (3V3)', red),
    ('BK', 'Q17', 'P17', 'beam black pair', ink),
]

def mlen(a, b): return math.ceil(dist(a, b) + 10)
def blen(holes): return math.ceil(sum(dist(a, b) for a, b in zip(holes, holes[1:])) + 6)

# ---------------------------------------------------------------- drawing helpers
def pin(k, back, col=gold):
    x, y = pos(k); dot(x, y, 7, '#869A99' if back else col)
def modules(back):
    def rect(a, b, col):
        (x1, y1), (x2, y2) = pos(a), pos(b)
        box(min(x1, x2) - 12, min(y1, y2) - 12, abs(x2 - x1) + 24, abs(y2 - y1) + 24, col)
    if not back:
        rect('A16', 'G9', ink); rect('J18', 'P12', ink); rect('I8', 'L2', '#20313B')
        x, y = pos('R14'); box(x - 12, pos('R8')[1] - 14, 172, y - pos('R8')[1] + 28, '#244F8B')
        x, y = pos('J18'); box(x + 40, y + 2, 76, 24, '#B5CBD3'); t(x + 78, y + 9, 'USB', 12, ink, True)
        x, y = pos('I8'); dot((x + pos('L8')[0]) / 2, y + 12, 7, '#14584E')
        t(pos('D12')[0], pos('D12')[1] + 10, 'TMC2209', 12, gold, True)
        t(pos('D12')[0], pos('D12')[1] - 6, 'TURNED 180', 10, '#FF9B7A', True)
        t(pos('M15')[0], pos('M15')[1] - 4, 'XIAO', 15, gold, True)
        t(pos('U11')[0] + 10, pos('U11')[1] + 4, 'MAX98357A', 12, gold, True)
        x, y = pos('W11'); box(x - 6, y - 26, 30, 64, '#13809C'); t(x + 9, y + 18, '+', 13, white, True); t(x + 9, y - 18, '-', 15, white, True)
        t(pos('U9')[0] + 8, pos('U9')[1] - 8, 'speaker pads', 10, white, True)
        x,y = pos('Q18')
        box(x-10,y-10,45,20,'#222222')
        t(x+13,y-28,'J',12,gold,True)
    for h in ('Q18','R18'): pin(h,back)
    for d, side in [(DRV_PWR, 1), (DRV_SIG, -1), (XL, 1), (XR, -1), (AMP, 1), (DIPL, 1), (DIPR, -1)]:
        for k, s in d.items():
            pin(k, back)
            if not back:
                x, y = pos(k); off = 12 if d in (DIPL, DIPR) else 26
                t(x + side * off, y - 4, s, 9 if d in (DIPL, DIPR) else 10, white, True)
def stroke(a, b, col, w=4):
    line(pos(a), pos(b), white, w + 3); line(pos(a), pos(b), col, w)
def pad(k, col):
    x, y = pos(k); dot(x, y, 9, white); dot(x, y, 6, col)
def mark(k, s, col, r=10):
    x, y = pos(k); dot(x, y, r, col); t(x, y - 3, s, 8 if len(s) > 2 else 9, white, True)
def parts(back):
    for a, b, name, val, la, lb in PARTS:
        if back:
            for h, l in ((a, la), (b, lb)):
                if l: stroke(h, l, '#C9A23A', 5)
                pad(h, orange)
        else:
            (x1, y1), (x2, y2) = pos(a), pos(b)
            line((x1, y1), (x2, y2), '#E6E0C8', 3)
            cx, cy = (x1 + x2) / 2, (y1 + y2) / 2
            if name.startswith('R'):
                for h in (a,b): pad(h, orange)
                c.saveState()
                c.translate(cx, cy)
                if x1 == x2: c.rotate(90)
                box(-27, -10, 54, 20, '#E8C66A', 8)
                t(0, -4, name, 11, ink, True)
                c.restoreState()
                continue
            box(cx - 15, cy - 9, 30, 18, '#E8C66A' if name.startswith('R') else '#C96A3A', 8)
            t(cx, cy - 4, name, 9, ink, True)
def bares(col=silver):
    for _, holes, net, _ in BARE:
        for a, b in zip(holes, holes[1:]): stroke(a, b, col, 5)
        (x1, y1), (x2, y2) = pos(holes[0]), pos(holes[-1])
    for a, b in BRIDGES: stroke(a, b, col, 6)
def landmarks(i):
    for a,b in [('A16','G9'),('J18','P12'),('R14','X8'),('I8','L2'),('Q18','R18')]:
        x,y=pos(a); u,v=pos(b)
        c.setStrokeColor(C(teal)); c.setLineWidth(1.4); c.setDash(4,3)
        c.roundRect(min(x,u)-11,min(y,v)-11,abs(x-u)+22,abs(y-v)+22,6,stroke=1,fill=0)
        c.setDash()
    def tag(x,y,s,col=ink,n=12):
        w=c.stringWidth(s,'Helvetica-Bold',n)+10
        box(x-w/2,y-9,w,18,col,4); t(x,y-4,s,n,white,True)
    tag(601,440,'TMC2209')
    tag(601,418,'motor driver',teal)
    tag(376,466 if i!=3 else 438,'XIAO')
    tag(160,377,'MAX98357A')
    tag(160,355,'audio amp',teal)
    tag(439,200,'AHCT',ink,11)
    tag(439,179,'125',ink,11)
    tag(439,152,'buffer',teal,11)
    tag(221,527,'J',orange)
    if i==4:
        tag(380,350,'R3  1k',orange,11)
        line((404,350),(417,350),orange,1.5)
    else: tag(464,351,'R3  1k',orange,11)
    tag(550,269,'R4  10k',orange)
    line((524,269),(509,269),orange,1.5)
    tag(325,278,'C1  100 nF',vio,11)
    line((358,278),(367,278),vio,1.5)
    for h in ['M8','M9']: pad(h,vio)
    if i==2:
        for x,y,s,col in [(206,303,'B1  GND',ink),(329,213,'B2  5V',red),(212,252,'B3  5V',red),(535,189,'B4  GND',ink)]:
            tag(x,y,s,col,11)
        for h,num in [('L2','8'),('L5','11'),('I3','6')]: mark(h,'X','#515563',10)
        tag(634,306,'VM',red,10)
        line((650,305),(668,302),red,1.5)

    t(389,16,'SOLDER SIDE    /    amp left    •    driver right    •    purple C1 capacitor    •    orange R3, R4 resistors',12,ink,True)
def underside(i, title, sub, show_bare=True):
    page(i, title, sub); board(True); modules(True); parts(True)
    if show_bare: bares()
    landmarks(i)

cuts = []
def jumpers(rows, colors):
    y = 600
    for n, (ident, a, b, desc) in enumerate(rows):
        col = colors[n % len(colors)]; stroke(a, b, col)
        mm = mlen(a, b); cuts.append([ident, a, b, mm, 3, desc])
        box(790, y - 6, 42, 22, col); t(811, y + 1, ident, 12, white, True)
        t(842, y, f'{a}  >  {b}', 15); tr(1068, y, f'{mm} mm', 14, col)
        t(842, y - 20, desc, 12, bold=False)
        y -= 48
    for n, (ident, a, b, _) in enumerate(rows):
        for k in (a, b): mark(k, ident[1:], colors[n % len(colors)], 11)
    return y

PAL = [teal, blue, vio, orange, red, '#8E356D', green, ink]

# ================================================================ page 1
page(1, 'What goes where', 'Component side. Lay both resistors flat. Each spans four holes (7.62 mm between leads). Leave the two middle holes empty.')
board(False); modules(False); parts(False)
for code, hole, _, _, col in EXT:
    if hole[0] != 'A': mark(hole, code, col, 9)
y = card(600, 'Modules  /  XIAO soldered in',
         'XIAO  J18-J12 and P18-P12, USB up.',
         'TMC2209  A16-A9 and G16-G9, TURNED 180:',
         'VM at A9 bottom-left, EN at G9, DIR at G16.',
         'MAX98357A header  R14 (LRC) to R8 (VIN).',
         '74AHCT125  pin 1 at I8, notch up.')
y = card(y, 'Resistors, capacitor and J',
         'R3  1 k     H11 + K11   (D6 to RX)',
         'R4  10 k    H7 + H10    (pin 2 to ground)',
         'C1  100 nF  M8 + M9     (5 V to ground)',
         'J   Two male pins at Q18 and R18.', 'Fit a female-to-female wire for normal use.', col=orange)
y = card(y, 'Lettered dots',
         'Holes for wires leaving the board.',
         'Page 6 says which lead goes in each.', col=ink)
y = card(y, 'Before any solder',
         'Mark VM next to A9 with a pen. A driver',
         'plugged in the usual way round dies.', col=red)
c.showPage()

# ================================================================ page 2
underside(2, 'Underside 1  /  buses, bridges and leads', 'Flip the board over. Solder these before any insulated wire. Grey = bare tinned wire, gold = the part\'s own lead.')
for _, holes, net, _ in BARE:
    for h in holes: pad(h, red if net == '5V' else ink)
pad('M9',vio)
y = 600
for ident, holes, net, note in BARE:
    L = blen(holes); cuts.append([ident, holes[0], holes[-1], L, 0, 'BARE  ' + note])
    t(790, y, f'{ident}   {" > ".join(holes)}', 15, red if net == '5V' else ink); tr(1068, y, f'{L} mm', 14, teal)
    t(790, y - 19, note + '. Solder at every pin it passes.', 11.5, bold=False); y -= 44
y = card(y - 4, 'Bridge  /  next-door pads', 'I8 to I9   DIP pin 1 onto the ground bus.', 'P18 to Q18 only. Keep R18 separate.', 'L3 to L4 only (pins 9 and 10).')
y = card(y, 'Leads bent onto pins', 'R3  H11 to G12 (RX), K11 to J12 (D6).',
         'R4  H7 to I7 (pin 2), H10 to I9 (ground).', 'C1: M8 lead onto L8 (pin 14); M9 into the bus.', col=orange)
y = card(y, 'X = leave disconnected', 'No wires on 6 (I3), 8 (L2) or 11 (L5).', 'Page 3 uses insulated W14 and W15', 'to skip pins 11 and 6. No +5 V on pins 1-7.', col=ink)
card(y, 'Match the parts first', 'Dashes show parts on the other side.', 'C1 is the capacitor. R3 and R4 are resistors.', 'Use the USB edge and driver to orient the', 'board. Printed coordinates may differ.', col=vio)
c.showPage()

# ================================================================ page 3
underside(3, 'Underside 2  /  power wires', 'Insulated wires. For W14 and W15 keep insulation over the skipped pin. Bend around it and trim exposed ends at the joint.')
jumpers(JUMP_PWR, PAL)
card(242, 'Notes', 'W1 runs down column P over the XIAO pin', 'tails: insulated wire only.', 'W5 is the longest: 3V3 across to VIO.', 'W4 ends at R18. Q18 goes to P18.', 'Pull the loop off both pins for XIAO USB.', col=ink)
c.showPage()

# ================================================================ page 4
underside(4, 'Underside 3  /  driver and LED signal', 'XIAO D3-D6 pins to the driver beside it. D6 already reaches RX through R3; W9 adds D7.')
jumpers(JUMP_DRV, PAL[2:] + PAL[:2])
card(330, 'Leave open', 'MS1 G10, MS2 G11, TX G13, CLK G14.', 'D0 J18 is spare.', col=ink)
c.showPage()

# ================================================================ page 5
underside(5, 'Underside 4  /  amp', 'Three short hops across column Q from the XIAO D8-D10 pins to the amp header.')
jumpers(JUMP_AMP, [vio, teal, orange])
card(430, 'Leave open', 'GAIN R11 and SD R10.', 'Speaker wires go on the amp\'s', '+ and - pads, neither to ground.', col=ink)
c.showPage()

# ================================================================ page 6
underside(6, 'Wires that leave the board', 'Push each lead in from the component side at its lettered hole, bend the tip onto the pin named, solder.', show_bare=True)
for code, hole, onto, desc, col in EXT:
    if onto: stroke(hole, onto, col, 4)
    mark(hole, code, col, 10)
y = 600
for code, hole, onto, desc, col in EXT:
    box(790, y - 5, 30, 19, col); t(805, y, code, 10, white, True)
    t(828, y, f'{hole}' + (f' > {onto}' if onto else ' pin tail'), 13); t(912, y, desc, 11.5, bold=False); y -= 27
t(790, y - 6, 'Driver leads (column A) are at the board', 11.5, red, bold=False)
t(790, y - 22, 'edge: solder straight to the header tails.', 11.5, red, bold=False)
t(790, y - 42, 'Beam: emitter red gets R1 1 k + R2 330', 11.5, bold=False)
t(790, y - 58, 'in series, heat-shrunk, then joins receiver red.', 11.5, bold=False)
t(790, y - 74, 'Join both blacks. Emitter white: tape off.', 11.5, bold=False)
c.showPage()

# ================================================================ page 7: cut list
page(7, 'Cut list', 'Tip to tip before stripping. Insulated: strip 3 mm each end (6 mm + 4 mm bend added). Bare: no strip.')
cols = [40, 100, 160, 220, 290]
for h, rows in enumerate([cuts[:9], cuts[9:]]):
    x = 40 + 530 * h
    box(x, 573, 486, 34, ink)
    for off, s in zip([12, 70, 130, 190, 250], ['WIRE', 'FROM', 'TO', 'CUT', 'WHAT']): t(x + off, 585, s, 13, white)
    for j, (k, a, b, mm, strip, desc) in enumerate(rows):
        y = 546 - 30 * j
        if j % 2 == 0: box(x, y - 8, 486, 28, '#E1EBE7')
        for off, s in zip([12, 70, 130, 190, 250], [k, a, b, f'{mm}', desc]): t(x + off, y, s, 12, teal if off == 190 else ink, bold=off < 200)
t(40, 112, f'{sum(1 for r in cuts if r[0].startswith("W"))} insulated wires, {sum(1 for r in cuts if r[0].startswith("B"))} bare buses, 3 bridges. Plus one removable female-to-female wire for J.', 15)
t(40, 84, 'Use thin solid-core hookup wire (24-26 AWG) for W wires; resistor lead offcuts or stripped solid core for B buses.', 13, bold=False)
t(40, 60, 'Lay each wire flat against the board; cut, strip, and dry-fit before soldering both ends.', 13, bold=False)
c.showPage()

# ================================================================ page 8: tray
page(8, 'Board on the tray', 'Top view. Same position and orientation as before: USB edge toward the rear grille, row 01 toward the motor.')
def xy(x, y): return (335 + 2.8 * x, 330 + 2.8 * y)
def rect(x, y, w, h, ang, label, col):
    c.saveState(); c.translate(*xy(x, y)); c.rotate(ang); box(-1.4 * w, -1.4 * h, 2.8 * w, 2.8 * h, col); t(0, -4, label, 12, white, True); c.restoreState()
pts = [xy(108 * math.cos(i * math.pi / 3), 108 * math.sin(i * math.pi / 3)) for i in range(6)]
for a, b in zip(pts, pts[1:] + pts[:1]): line(a, b, ink, 6)
rect(0, 77, 15, 24, 0, 'PD', orange); rect(0, 0, 42.3, 42.3, -30, 'MOTOR', ink)
rect(-43.3, 25, 70, 50, 60, 'PERFBOARD', teal); rect(20, 47, 22, 17, 0, 'BUCK', red)
for lab, lx in [('A end: driver, 9 V, motor', -29), ('X end: amp', 29)]:
    px, py = -43.3 + lx * math.cos(math.radians(60)), 25 + lx * math.sin(math.radians(60))
    dot(*xy(px, py), 6, gold); t(xy(px, py)[0] + 10, xy(px, py)[1] - 4, lab, 11, ink)
t(335, 612, 'REAR   /   USB-C', 13, ink, True); t(335, 40, 'FRONT   /   FIGURE EIGHT', 13, ink, True)
for j, (tt, ss) in enumerate([('MP1584 buck', ['Off the board, beside it, adjuster up.', 'Insulating pad under it.']),
                              ('Driver end moved', ['Driver is now at the A end (away from', 'the PD board): 9 V pair P2 is longer.']),
                              ('Service', ['Unplug main power. Remove the wire from both J pins.', 'Program over XIAO USB. Disconnect USB before refitting J.'])]):
    t(662, 580 - j * 110, tt, 17, teal)
    for k, s in enumerate(ss): t(662, 557 - j * 110 - k * 19, s, 13, bold=False)
c.showPage()

# ================================================================ page 9: harness
harness = [
    ('P1', 'PD + / -', 'Buck IN+ / IN-', 2, 95, '9 V pair. Branch at the PD.'),
    ('P2', 'PD + / -', 'A9 / A10', 2, 175, '9 V to driver. C2 1000 uF at the PD.'),
    ('P3', 'Buck OUT+ / OUT-', 'N6 / N10', 2, 110, 'Regulated 5 V pair.'),
    ('M1', 'Motor', 'A11-A14', 4, 210, 'Use the motor tail first.'),
    ('B1', 'Receiver W / R / K', 'I17 / Q16 / Q17', 3, 280, 'Reds and blacks joined to emitter.'),
    ('B2', 'Emitter R / K', 'into B1 reds / blacks', 2, 280, 'R1 + R2 in emitter red.'),
    ('F1', 'P6 / O10 / H6', 'Front + / - / DIN', 3, 245, 'R5 330 at DIN. C3 at input.'),
    ('F2', 'Front out', 'Rim in', 3, 260, '3-pin disconnect.'),
    ('S1', 'Amp + / -', 'Speaker + / -', 2, 175, '2-pin disconnect. Twist.'),
]
page(9, 'Leads off the board', 'Starting lengths with service slack, not measured routes. Cut long, lay each in the tray, trim once the deck is on.')
for x, s in zip([40, 100, 300, 500, 580, 680], ['ID', 'FROM', 'TO', 'WIRES', 'mm EACH', 'NOTE']): t(x, 585, s, 14, teal)
for j, row in enumerate(harness):
    y = 546 - 42 * j
    if j % 2 == 0: box(30, y - 11, 1040, 36, '#E1EBE7')
    for x, v in zip([40, 100, 300, 500, 580, 680], row): t(x, y, str(v), 14, ink, bold=x < 120)
t(40, 128, 'C2 and C3 are 1000 uF electrolytics, stripe to minus, at least 16 V and 10 V. R5 is 330 ohm in the LED data lead at the first LED.', 13, bold=False)
t(40, 104, 'R1 1 k and R2 330 go in series in the emitter red lead (1.33 k total, bench proven). Heat-shrink both.', 13, bold=False)
t(40, 80, 'P2 grew from 115 mm (rev C) because the driver moved to the A end of the board.', 13, bold=False)
c.showPage()

# ================================================================ page 10: checks
page(10, 'Meter checks before power', 'Both USB cables and J disconnected. Check each supply separately. For signals, check each pair separately. Use resistance mode for R3 and R4.')
groups = [
    ('5 V', 'L3-L4, L6-L8, R7, R8 (amp VIN), M8, N6, P6, Q7, R18'),
    ('XIAO 5V', 'P18 to Q18 should beep. No direct short from Q18 to R18. Fit the loop and verify continuity, then remove it.'),
    ('Ground', 'I9-R9, I8, I2, I4-I5, M9, P17, Q17, A10, N10, O10'),
    ('Outputs', 'Check I3, L2 and L5 for solder bridges to adjacent pads or either rail. Leave all three unwired.'),
    ('3V3', 'P16, A15 (VIO), Q16'),
    ('Driver', 'J15-G9 (EN), J14-G15 (STEP), J13-G16 (DIR), P12-G12 (RX)'),
    ('R3 and R4', 'J12 to G12 reads 1 k. I7 to I8 reads 10 k.'),
    ('Amp', 'P13-R13 BCLK, P14-R14 LRC, P15-R12 DIN. R10 and R11 open.'),
    ('LED / beam', 'J16-I7, I6-H6, J17-I17. A9 (VM) not to 5 V or ground.'),
]
for j, (a, b) in enumerate(groups):
    y = 590 - j * 33; t(40, y, a, 15, teal); t(170, y, b, 14, bold=False)
for i, s in enumerate(['No shorts between 9 V, 5 V, 3V3 and ground. Set the PD to 9 V and check it.',
                       'Buck alone: trim to 5.0 V before anything is plugged in.',
                       'Main power and J off for XIAO USB. Unplug USB, refit the loop on J, then use main power for lights and sound.',
                       'Driver last, the turned-round way: VM at A9. Never unplug a powered motor.',
                       'All loads together before closing: check 5 V stays up and the buck stays cool.']):
    t(40, 262 - i * 33, f'{i + 1}    {s}', 14, bold=False)
c.showPage(); c.save()

with open(o / 'Jellybee-cuts.csv', 'w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['Wire', 'From', 'To', 'Cut mm', 'Strip mm per end', 'What'])
    w.writerows(cuts); w.writerow([])
    w.writerow(['Harness', 'From', 'To', 'Count', 'Starting mm each', 'Note']); w.writerows(harness)
print('ok', len(cuts))
