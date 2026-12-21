from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor as C
from pathlib import Path
o=Path('../../files/jelly-bean-dispenser/wiring')
c=Canvas(str(o/'Jellybee-audio.pdf'),pagesize=(1100,770))
c.setTitle('Jellybee | Bench assembly')
ink='#102A38';teal='#007568';gold='#FFCF63';red='#B93238';blue='#2159BA';vio='#7941A5';orange='#AD5015';white='#FFFFFF'
def box(x,y,w,h,col,r=6):
 c.setFillColor(C(col));c.roundRect(x,y,w,h,r,fill=1,stroke=0)
def t(x,y,s,n=14,col=ink,mid=False):
 c.setFont('Helvetica-Bold',n);c.setFillColor(C(col));(c.drawCentredString if mid else c.drawString)(x,y,s)
def dot(x,y,r,col):
 c.setFillColor(C(col));c.circle(x,y,r,fill=1,stroke=0)
def line(a,b,col,w=3):
 c.setStrokeColor(C(col));c.setLineWidth(w);c.line(*a,*b)
def page(i,title,sub):
 box(0,0,1100,770,'#F6F5F0',0);t(32,735,'JELLYBEE     /     WORKBENCH                                      16C     +     XIAO ESP32-C6',13,teal);t(1060,735,str(i)+'/6',14)
 t(32,688,title,34);t(32,659,sub,16);line((32,632),(1068,632),ink,1)
def card(y,title,*lines,col=teal):
 t(800,y,title,17,col)
 for j,s in enumerate(lines):t(800,y-22-j*18,s,13)
def pos(k):
 a=ord(k[0])-65
 return (101+25*(23-a if rev else a),102+25*(int(k[1:])-1))
def board(back=False):
 global rev
 rev=back
 box(46,72,685,485,'#D5E4E0' if back else '#14584E',12)
 for x in [66,711]:
  for y in [90,539]:dot(x,y,12,ink);dot(x,y,9,white)
 for a in 'ABCDEFGHIJKLMNOPQRSTUVWX':
  x=pos(a+'1')[0]
  for y in [49,569]:t(x,y,a,14,ink,True)
  for i in range(1,19):
   x,y=pos(a+str(i));dot(x,y,6,'#ABC2BC' if back else '#8DAE9F');dot(x,y,3,white if back else '#07372F')
 for i in range(1,19):
  y=pos('A'+str(i))[1]
  for x in [28,750]:t(x,y-5,'%02d'%i,13,ink,True)
 t(389,603,'USB EDGE    /    KEEP THIS EDGE AT THE TOP',14,teal,True)
 t(389,17,'SOLDER SIDE    /    X at left, A at right' if back else 'COMPONENT SIDE    /    A at left, X at right',13,ink,True)
def end():c.showPage()
mods=[('C','I',18,'XIAO','D0 D1 D2 D3 D4 D5 D6','5V GND 3V3 D10 D9 D8 D7'),('P','V',16,'2209','EN MS1 MS2 RX TX CLK STEP DIR','VM GND A2 A1 B1 B2 VIO GND'),('D','G',8,'125','1 2 3 4 5 6 7','14 13 12 11 10 9 8')]
def modules(back=False):
 for a,b,i,label,l,r in mods:
  x,y=pos(a+str(i));u=pos(b+str(i))[0];v=y-25*(len(l.split())-1)
  if not back:
   box(x-11,v-12,u-x+22,y-v+24,ink)
   t((x+u)/2,(y+v)/2-4,label,9 if a=='D' else 14,gold,True)
   if a=='C':box(x+34,y-12,82,33,'#B5CBD3');t(x+75,y,'USB',13,ink,True)
   if a=='D':dot(x+37,y+12,9,'#14584E');dot(x+12,y+8,3,gold)
  for side,pins,h in [(x,l,1),(u,r,-1)]:
   for j,s in enumerate(pins.split()):
    yy=y-25*j;dot(side,yy,7,"#869A99" if back else gold)
    if not back:t(side+h*(14 if a=='D' else 28),yy-4,s,11,white,True)
def mark(k,s,col):
 x,y=pos(k);dot(x,y,10,col);t(x,y-3,s,9,white,True)
page(1,'Place the three core parts','Use your photographed face as the top. Fit the headers loose and check all three footprints before soldering.')
board();modules()
box(415,108,215,180,'#226D63')
t(522,223,'MAX98357A',19,white,True);t(522,198,'M02 to V08',14,gold,True);t(522,170,'Dry-fit area only',13,white,True);t(522,147,'Audio wiring on page 6',13,white,True)
for k,v in zip(range(7,2,-1),'BLD5-'):mark('L'+str(k),v,blue if k>4 else red if k==4 else ink)
c.saveState();c.translate(931,528);c.rotate(180);c.drawImage('../../files/t-770afzny/photo-2026-12-16-004925.jpg',-130,-97,260,195);c.restoreState()
card(403,'01   Controller','C18 to C12    /    I18 to I12','USB points up. Check plug access.')
card(328,'02   BTT TMC2209 V1.3','P16 to P09    /    V16 to V09','EN at P16. VM at V16. Match labels.')
card(253,'03   SN74AHCT125N','D08 to D02    /    G08 to G02','DIP notch up. Pin 1 at D08.')
card(178,'Dry fit only','XIAO and driver span 6 pitch gaps.','Check motor and speaker clearance.','Keep the buck and amp on leads','until their actual fit is confirmed.',col=orange)
card(65,'Grid convention','A01 = lower-left hole in this guide.','Ignore the long edge pads.')
end()
def wire(a,b,col,via=[]):
 pts=[pos(a)]+[pos(k) for k in via]+[pos(b)]
 for p,q in zip(pts,pts[1:]):line(p,q,white,8);line(p,q,col,5)
 for p in [pts[0],pts[-1]]:dot(*p,10,white);dot(*p,7,col)
page(2,'Wire the supply rails','Flip left to right like a book. Keep USB up. Dots with matching labels share a supply through insulated wires.')
board(True);modules(True)
for lab,col,keys in [('9',orange,'V16'),('5',red,'I18 G08 G07 G04 D05'),('3',blue,'I16 V10'),('-',ink,'I17 V15 V09 D08 D04 D02 G06 G03')]:
 for k in keys.split():mark(k,lab,col)
for y,col,s in [(465,orange,'PD 9 V'),(408,red,'BUCK 5 V'),(351,blue,'XIAO 3V3'),(294,ink,'GROUND')]:
 box(340,y-15,105,30,col);t(392,y-5,s,13,white,True)
card(594,'9    Trigger output','9 V to V16 and buck IN+.','1000 µF across V16 (+) and V15 (-).',col=orange)
card(516,'5    Buck output','Set to 5.0 V before adding loads.','I18 via removable link, amp VIN,','LED power and all red pads.',col=red)
card(420,'3    Logic supply','I16 to V10 and both sensors.','Emitter red needs 1.33 k ohm in series.',col=blue)
card(342,'-    Common return','All dark marked pads, PD minus,','buck negatives, sensors, LEDs, amp.','Run motor and LED returns directly','to the supply return.',col=ink)
card(223,'Check before power','Cap stripe to ground. Check shorts.','Remove I18 supply link before USB.','Never hot-plug the motor.',col=orange)
card(124,'Board pads are isolated','Use separate wires for each net.','Center badges are a color key only.','No solder on unused pads.')
end()
page(3,'Connect the motor and beam','Solder side. Colored lines are insulated jumpers. Only the round endpoints connect. Crossings stay insulated.')
board(True);modules(True)
for a,b,col in [('C15','P16',teal),('C14','P10',orange),('C13','P09',vio),('I12','P13',blue),('C12','J11',red),('N11','P13',red)]:wire(a,b,col)
wire('J11','N11',ink);box(370,342,62,20,gold);t(401,348,'1k',12,ink,True)
for i,s,col in [(14,'A2',ink),(13,'A1',teal),(12,'B1',blue),(11,'B2',red)]:mark('V'+str(i),s,col)
mark('C17','IN',teal)
card(590,'Control jumpers','C15  to  P16       EN','C14  to  P10       STEP','C13  to  P09       DIR')
card(490,'UART on driver RX','I12 directly to P13.','C12 to J11, then 1 k ohm to N11.','N11 to P13. Both meet at RX.','Leave TX, CLK, MS1 and MS2 open.',col=blue)
card(368,'Bench motor colors','V14   A2   black      V13   A1   green','V12   B1   blue        V11   B2   red','Check both coil pairs with a meter.')
card(269,'Receiver','C17 to white. Red to I16 (3V3).','Black to common ground.')
card(192,'Emitter','I16 to 1 k ohm then 330  ohm then red.','Black to ground. Isolate white.','Keep beam clear on startup.')
card(93,'Optional input sense','Leave C18 open for initial tests.',col=orange)
end()
page(4,'Add the lights and sound','Solder side. Use the power connections on page 2 first. The buffer takes the D2 signal up to 5 V.')
board(True);modules(True)
wire('C16','D07',teal,['B15','B08'])
wire('D07','D04',vio,['A07','A04'])
box(665,188,22,52,gold);t(676,211,'10k',10,ink,True)
wire('G08','D02',orange,['H08','H01','D01'])
box(490,179,22,43,gold);t(501,197,'C',12,ink,True)
mark('D06','3',red)
for k,s in [('I13','B'),('I14','L'),('I15','D')]:mark(k,s,blue)
card(590,'Data and pull-down','C16 (D2) to D07 (pin 2).','10 k ohm from D07 to ground D04.','Purple shows the two endpoints.')
card(491,'Bypass capacitor','100 nF ceramic from G08 to D02.','Orange shows endpoints only.','Fit tight under the socket with','short insulated leads.',col=orange)
card(371,'LED output','Pad D06 (buffer pin 3) to a separate 330  ohm','at the first LED, then DIN.','Leave D03, G05 and G02 open.',col=red)
card(273,'MAX98357A amp','I13  D8     to BCLK','I14  D9     to LRC','I15  D10   to DIN','VIN to 5 V and GND to common.',col=blue)
card(150,'Speaker','Use both amp output terminals.','Neither speaker lead goes to GND.','Leave GAIN and SD open.')
card(47,'Use insulated wires at crossings',col=ink)
end()
page(5,'Connect the removable parts','Harness overview. Leave enough slack to lift the deck and test the figure eight alongside the tray.')
def unit(x,y,w,title,detail,col):
 box(x,y,w,72,col);t(x+w/2,y+43,title,16,white,True);t(x+w/2,y+18,detail,12,white,True)
def run(pts,col):
 for a,b in zip(pts,pts[1:]):line(a,b,col,4)
unit(40,512,190,'USB-C trigger','Check 9 V first',orange)
unit(340,512,190,'MP1584','Set 5.0 V unloaded',red)
unit(690,512,350,'5 V distribution','XIAO link   /   buffer   /   amp   /   LEDs',red)
run([(230,548),(340,548)],orange);run([(530,548),(690,548)],red)
run([(280,548),(280,440),(340,440)],orange)
unit(340,404,190,'TMC2209','VM and local capacitor',ink)
unit(690,404,350,'Stepper motor','Four leads   /   preserve coil pairs',ink)
run([(530,440),(690,440)],ink)
t(40,352,'FRONT LIGHTS     /     SIGNAL FLOWS LEFT TO RIGHT',15,teal)
for x,w,a,b in [(40,170,'Buffer pin 3','Pad D06'),(272,140,'330  ohm','Near first DIN'),(473,237,'Figure eight','15 LEDs   /   DIN to DOUT'),(823,217,'Removable rim','16 LEDs   /   DIN')]:unit(x,248,w,a,b,teal)
for a,b in [(210,272),(412,473),(710,823)]:run([(a,284),(b,284)],teal)
t(766,298,'JST',12,teal,True)
run([(592,248),(592,218),(930,218),(930,248)],red)
t(40,211,'Feed both sections with 5 V and common ground. Put 1000 µF at the first LED.',13,ink)
t(40,171,'Three wires across the rim connector carry 5 V, ground and front DOUT. Share ground across all modules.',14)
line((40,147),(1050,147),ink,1)
t(40,114,'01    Check each rail with a meter. Power down before changes. Leave the shell loose.',16)
t(40,81,'02    Disconnect motor power for the diffuser sketch. Test the front LEDs before glue.',16)
t(40,48,'03    Restore bench firmware for dispensing. Check full-load voltage and heat before closing.',16)
end()
page(6,'Wire the amp and removable speaker','Component side. L07 to L03 are five independent wire junctions. Match the printed amp labels in any physical order.')
box(40,344,270,242,ink)
t(62,555,'XIAO   /   SUPPLY',18,white)
box(430,344,118,242,'#DAEAE7')
t(489,555,'PADS',16,teal,True)
box(670,344,189,242,teal)
t(764,555,'MAX98357A',17,white,True)
for i,(label,pin,col) in enumerate([('I13    D8','BCLK',blue),('I14    D9','LRC / WS',vio),('I15    D10','DIN',teal),('Buck OUT+   5 V','VIN',red),('Common ground','GND',ink)]):
 y=519-i*38
 t(62,y-5,label,16,white);line((296,y),(680,y),col,5);dot(296,y,6,gold);dot(680,y,6,gold)
 box(459,y-14,60,28,col);t(489,y-5,'L0'+str(7-i),15,white,True);t(706,y-5,pin,15,white)
for y,lab,col in [(490,'+',red),(450,'-',ink)]:
 t(833,y-6,lab,18,white);line((853,y),(975,y),col,4);dot(853,y,6,gold)
box(890,437,29,67,'#BBCDD0');line((904,437),(904,504),white,2)
dot(1007,470,57,ink);dot(1007,470,44,'#47616D');dot(1007,470,23,ink)
t(964,548,'2-pin plug',14,ink,True);t(981,382,'4 ohm  /  3 W',15,ink,True)
t(42,309,'Keep both speaker wires on the amp outputs. Neither connects to ground. Leave SD and GAIN open for initial testing.',15,orange)
c.drawImage('../../files/t-770afzny/speaker-rim.png',38,21,338,257,preserveAspectRatio=True)
for y,h,a,b in [(247,'01    Trial placement','Rest the insulated amp over M02 to V08 with its output facing the right edge.','Use short leads to the L pads. Check clearance with the deck and speaker in place.'),(163,'02    Shell mounting','Seat the speaker cone toward the rear-left grille, magnet inward. Plug it in for testing.','Leave the rim unglued until the figure-eight test passes. Keep glue off the cone.'),(79,'03    Sound test','Start at low volume with an I2S test sketch. The motor and diffuser sketches are silent.','If there is no sound, check the module enable pin and confirm the labels before rewiring.')]:
 t(390,y,h,17,teal);t(390,y-22,a,14);t(390,y-41,b,14)
end();c.save()
