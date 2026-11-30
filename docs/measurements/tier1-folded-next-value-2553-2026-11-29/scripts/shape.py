import sys,re
from collections import Counter
# shape.py DIS TSV: edge moves `mov %B,%A` (tag e/h) whose straight-line code before them, back to a label or jump,
# has `lea k(%A),%B` followed later by a memory operand on (%A) (the folded read of the old value)
dis,tsv=sys.argv[1:3]
cnt={}; kind={}
for ln in open(tsv):
    if ln.startswith('#ins\t'):
        l=ln.rstrip('\n').split('\t'); a=int(l[2],16); cnt[a]=int(l[5]); kind[a]=l[3]
rows=[];fn=None
for ln in open(dis):
    m=re.match(r'^([0-9a-f]+) <(.*)>:',ln)
    if m: fn=m.group(2); continue
    m=re.match(r'^\s*([0-9a-f]+):\s*(.*)$',ln.rstrip())
    if m: rows.append((int(m.group(1),16),fn,m.group(2)))
tot=Counter(); sites=[]
for i,(a,f,t) in enumerate(rows):
    if kind.get(a) in ('e','h') and cnt.get(a,0)>0:
        m=re.match(r'mov\s+%(\w+),%(\w+)$',t)
        if not m: continue
        B,A=m.group(1),m.group(2)
        seen_mem=False; hit=False
        for j in range(i-1,max(i-12,0),-1):
            a2,f2,t2=rows[j]
            if f2!=f or re.match(r'j\w+\s',t2) and j!=i-1: break
            if re.search(r'\(%'+A+r'[,)]',t2) and not t2.startswith('lea'): seen_mem=True
            if re.match(r'lea\s+-?(0x)?[0-9a-f]+\(%'+A+r'\),%'+B+'$',t2):
                hit=seen_mem; break
        if hit:
            tot[f]+=cnt[a]; sites.append((cnt[a],f,hex(a),t))
for c,f,a,t in sorted(sites,reverse=True)[:15]: print(c,f,a,t)
print('total',sum(tot.values()), 'functions',len(tot))
