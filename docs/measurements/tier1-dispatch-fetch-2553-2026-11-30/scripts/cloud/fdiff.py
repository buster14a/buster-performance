import re,sys,difflib
# fdiff.py A B FUNC: annotated diff of FUNC between runs A and B (dirs with st.tsv/speedtest1.dis or lua)
A,B,F=sys.argv[1:4]; prog=sys.argv[4] if len(sys.argv)>4 else 'st'
def load(d):
    tsvs=[f'{d}/st.tsv'] if prog=='st' else [f'{d}/{p}.tsv' for p in ['calls','tables','strings','arithmetic','closures']]
    dis=f'{d}/speedtest1.dis' if prog=='st' else f'{d}/lua.dis'
    cnt={}
    for t in tsvs:
        for ln in open(t):
            if ln.startswith('#ins\t'):
                l=ln.rstrip('\n').split('\t')
                if l[1]==F: a=int(l[2],16); k,c=cnt.get(a,(l[3],0)); cnt[a]=(l[3],c+int(l[5]))
    rows=[];on=False
    for ln in open(dis):
        m=re.match(r'^([0-9a-f]+) <(.*)>:',ln)
        if m: on=(m.group(2)==F); continue
        if on:
            m=re.match(r'^\s*([0-9a-f]+):\s*(.*)$',ln.rstrip())
            if m:
                a=int(m.group(1),16); k,c=cnt.get(a,(' ',0)); rows.append((a,k,c,re.sub(r'-?0x[0-9a-f]+\(%rip\)','RIP',re.sub(r'[0-9a-f]{4,} <[^>]*>','T',m.group(2)))))
    return rows
a=load(A); b=load(B)
sm=difflib.SequenceMatcher(None,[r[3] for r in a],[r[3] for r in b],autojunk=False)
for op,i1,i2,j1,j2 in sm.get_opcodes():
    if op=='equal': continue
    for r in a[max(0,i1-3):i2]: print('- %6x %s %8s %s'%(r[0],r[1],r[2] or '',r[3]))
    for r in b[j1:j2]: print('+ %6x %s %8s %s'%(r[0],r[1],r[2] or '',r[3]))
    print('--')
