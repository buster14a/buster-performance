import sys,re
# annot.py DIS TSV FUNC: the function's disassembly with each executed instruction's tag and count
dis,tsv,fn=sys.argv[1:4]
ins={}
for ln in open(tsv):
    if ln.startswith('#ins\t'):
        l=ln.rstrip('\n').split('\t')
        if l[1]==fn: ins[int(l[2],16)]=(l[3],int(l[5]))
on=False
for ln in open(dis):
    m=re.match(r'^([0-9a-f]+) <(.*)>:',ln)
    if m: on=(m.group(2)==fn); continue
    if on:
        m=re.match(r'^\s*([0-9a-f]+):\s*(.*)$',ln.rstrip())
        if m:
            a=int(m.group(1),16); k,c=ins.get(a,(' ',0))
            print('%6x %s %10s  %s'%(a,k,c if c else '',m.group(2)))
        elif ln.strip()=='' : pass
