import re, collections, sys
S='/tmp/claude-0/-home-user/75fdd35f-9cce-50af-b37b-f3fce6670259/scratchpad/zyd/annotlex'
af, lf = sys.argv[1], sys.argv[2]
pct={}; order=[]; ins={}
for line in open(af):
    a,p,i=line.split(' ',2); a=int(a,16); pct[a]=float(p); order.append(a); ins[a]=i.strip()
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
    if ln==0 and fr and fr[-1][0]=='front_lex_text' and fr[-1][2]!=2551: ln=fr[-1][2]
    if ln==0: ln=last
    else: last=ln
    line_of[a]=ln
def reg(ln):
    if 2059 <= ln <= 2400: return 'block loop'
    if 2401 <= ln <= 2416: return 'word marks'
    if 2417 <= ln <= 2500: return 'name lookups'
    if 2501 <= ln <= 2523: return 'numbers'
    if 2524 <= ln <= 2535: return 'hits'
    return 'other'
region=collections.Counter(); cl=collections.Counter()
for a in order:
    region[reg(line_of[a])]+=pct[a]; cl[line_of[a]]+=pct[a]
for r,v in region.most_common(20): print('%6.2f %s'%(v,r))
print()
for ln,v in sorted(cl.items()):
    if v>=0.3: print('%6.2f %d'%(v,ln))
