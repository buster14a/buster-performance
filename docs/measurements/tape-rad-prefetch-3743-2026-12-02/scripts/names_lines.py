import re, collections, sys
af, lf = sys.argv[1], sys.argv[2]
pct={}; order=[]
for line in open(af):
    a,p,i=line.split(' ',2); a=int(a,16); pct[a]=float(p); order.append(a)
frames={}; cur=None
L=open(lf).read().split('\n'); k=0
while k<len(L):
    l=L[k]
    if l.startswith('0x'):
        cur=int(l,16); frames[cur]=[]; k+=1; continue
    if cur is not None and k+1<len(L):
        m=re.search(r'([^/]+):(\d+)',L[k+1]); frames[cur].append((l, m.group(1) if m else '?', int(m.group(2)) if m else 0)); k+=2; continue
    k+=1
last=0; line_of={}
for a in sorted(order):
    fr=frames.get(a,[])
    ln=0
    for fn,f,n in fr:
        if fn=='front_lex_core': ln=n; break
    if ln==0 and fr and fr[-1][0]=='front_lex_text': ln=fr[-1][2]
    if ln==0: ln=last
    else: last=ln
    line_of[a]=ln
c=collections.Counter()
for a in order:
    ln=line_of[a]
    if 2673<=ln<2760 or 1660<=ln<=1700: c[ln]+=pct[a]
tot=sum(c.values())
for ln,v in sorted(c.items()):
    if v>=0.4: print('%6.2f %d'%(v,ln))
print('total', round(tot,2))
