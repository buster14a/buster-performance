import sys,re
# hot.py DIS TSV FUNC [MIN]: the function's executed edge instructions (e h x T t U u) of at least MIN, with the 6 instructions before
dis,tsv,fn=sys.argv[1:4]; mn=int(sys.argv[4]) if len(sys.argv)>4 else 100000
ins={}
for ln in open(tsv):
    if ln.startswith('#ins\t'):
        l=ln.rstrip('\n').split('\t')
        if l[1]==fn: ins[int(l[2],16)]=(l[3],int(l[5]))
rows=[];on=False
for ln in open(dis):
    m=re.match(r'^([0-9a-f]+) <(.*)>:',ln)
    if m: on=(m.group(2)==fn); continue
    if on:
        m=re.match(r'^\s*([0-9a-f]+):\s*(.*)$',ln.rstrip())
        if m:
            a=int(m.group(1),16); k,c=ins.get(a,(' ',0)); rows.append((a,k,c,m.group(2)))
shown=set()
for i,(a,k,c,t) in enumerate(rows):
    if k in 'ehxTtUu' and k!=' ' and c>=mn:
        for j in range(max(0,i-6),min(len(rows),i+3)):
            if j in shown: continue
            shown.add(j); a2,k2,c2,t2=rows[j]
            print('%6x %s %9s %s %s'%(a2,k2,c2 if c2 else '',t2[:60], '<==' if j==i else ''))
        print('--')
