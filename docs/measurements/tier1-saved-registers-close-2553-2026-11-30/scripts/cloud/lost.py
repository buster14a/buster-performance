import re,sys
from collections import Counter
# lost.py FILTERED.dis HEAD.dis BASE.dis MAINDIR HEADDIR: functions the rule changes (head vs base) that the filtered build
# leaves as base's, priced by callgrind (HEADDIR - MAINDIR per function).
def funcs(path):
    d={}; cur=None
    for ln in open(path):
        m=re.match(r'^[0-9a-f]+ <(.+)>:$',ln)
        if m: cur=m.group(1); d[cur]=[]; continue
        if cur and '\t' in ln:
            parts=ln.split('\t',1)
            ins=parts[1].strip(); ins=re.sub(r'<[^>]*>','<>',ins); ins=re.sub(r'(0x)?[0-9a-f]+\b','N',ins)
            d[cur].append(ins)
    return d
f,h,b=[funcs(p) for p in sys.argv[1:4]]
def load(dr):
    c=Counter()
    for ln in open(f'{dr}/st.tsv'):
        l=ln.rstrip('\n').split('\t')
        if len(l)==4 and not l[0].startswith('#'): c[l[0]]+=int(l[3])
    return c
cm=load(sys.argv[4]); ch=load(sys.argv[5])
changed=[n for n in h if h[n]!=b.get(n)]
lost=[n for n in changed if f.get(n)!=h[n]]
other=[n for n in f if f[n]!=h.get(n) and n not in changed]
print('functions changed by the rule', len(changed), 'filter keeps', len(changed)-len(lost), 'lost', len(lost), 'other diffs', len(other))
tot=0
for n in sorted(lost, key=lambda n: ch[n]-cm[n]):
    d=ch[n]-cm[n]; tot+=d
    print(f'  {n:40s} {d:+d} same-as-base={f.get(n)==b.get(n)}')
print('lost callgrind gain', tot)
kept=sum(ch[n]-cm[n] for n in changed if n not in lost); print('kept gain', kept)
