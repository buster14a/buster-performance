import re,sys
# fshow.py DIR FUNC [prog] [min]: FUNC's disassembly with summed counts and tags (lua: five scripts; st: speedtest1)
D,F=sys.argv[1:3]; prog=sys.argv[3] if len(sys.argv)>3 else 'lua'; mn=int(sys.argv[4]) if len(sys.argv)>4 else 0
tsvs=[f'{D}/st.tsv'] if prog=='st' else [f'{D}/{p}.tsv' for p in ['calls','tables','strings','arithmetic','closures']]
dis=f'{D}/speedtest1.dis' if prog=='st' else f'{D}/lua.dis'
cnt={}
for t in tsvs:
    for ln in open(t):
        if ln.startswith('#ins\t'):
            l=ln.rstrip('\n').split('\t')
            if l[1]==F:
                a=int(l[2],16); k,c=cnt.get(a,(l[3],0)); cnt[a]=(l[3],c+int(l[5]))
on=False
for ln in open(dis):
    m=re.match(r'^([0-9a-f]+) <(.*)>:',ln)
    if m: on=(m.group(2)==F); continue
    if on:
        m=re.match(r'^\s*([0-9a-f]+):\s*(.*)$',ln.rstrip())
        if m:
            a=int(m.group(1),16); k,c=cnt.get(a,(' ',0))
            if c>=mn: print('%6x %s %9s %s'%(a,k,c if c else '',m.group(2)))
