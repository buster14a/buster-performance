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
    if ln==0 and fr and fr[-1][0]=='front_lex_text' and fr[-1][2] not in (0,): ln=fr[-1][2]
    if ln==0: ln=last
    else: last=ln
    line_of[a]=ln
def reg(ln):
    if 2236 <= ln < 2316: return 'setup + plain call'
    if 2316 <= ln < 2656: return 'general block loop'
    if 2656 <= ln < 2673: return 'word marks'
    if 2673 <= ln < 2760: return 'name lookups'
    if 2760 <= ln < 2787: return 'numbers (small calls)'
    if 2787 <= ln < 2811: return 'hits + end'
    if 1660 <= ln <= 1700: return 'name lookups (helpers)'
    if 1895 <= ln <= 1915: return 'places_append'
    return 'other %d' % ln
region=collections.Counter()
for a in order: region[reg(line_of[a])]+=pct[a]
for r,v in region.most_common(12): print('  %6.2f %s'%(v,r))
