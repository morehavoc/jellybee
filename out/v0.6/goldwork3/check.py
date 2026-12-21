import re,sys,collections
d=collections.defaultdict(list);o=0;x=y=0
for l in open(sys.argv[1]):
 if l.startswith('; OBJECT_ID:'):o=l.split()[-1]
 if l.startswith('; FEATURE: Outer wall'):d[o].append((round(x),round(y)))
 if l.startswith(('G1 ','G2 ','G3 ')):
  t=dict(re.findall(r'([XY])([-\d.]+)',l.split(';')[0]));x=float(t.get('X',x));y=float(t.get('Y',y))
for k,a in d.items():print(k,len(a),collections.Counter(a).most_common(8),a[-5:])
