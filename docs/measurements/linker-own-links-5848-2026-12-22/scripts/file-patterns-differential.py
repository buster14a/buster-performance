import subprocess,sys
S,CL=sys.argv[1:]
L={'buster':[S+'/q'],'lld':[CL+'/ld.lld'],'gnu':['ld.bfd']}
P=['*','d/p_a.o','d/p_?.o','d/p_[bc].o','d/*.o','p_a.o','*p_a.o','d/libp.a:p_c.o','d/libp.a:','*libp.a:',':d/p_*.o','d/p_a.o ','*:p_c.o','KEEP(d/p_b.o','3x.o','d/lib*:p_c.o','x','EXCLUDE_FILE','"d/p_a.o"','"d/p _a.o"','"d/p_a.o','KEEP("d/p_?.o"','"*"','d/p_[!a].o','d/p_[^a].o','a=ABSOLUTE(4);d/p_a.o']
bad=0
for p in P:
    keep=p.startswith('KEEP('); pre=''
    if ';' in p: pre,p=p.split(';'); pre+=';'
    open('t.ld','w').write('SECTIONS { .text.picked : { %s %s(.text.pick)%s } } INSERT BEFORE .text;\n'%(pre,p,')' if keep else ''))
    o={}
    for n,l in L.items():
        q=subprocess.run(l+['-static','-T','t.ld','d/s.o','d/p_a.o','d/p_b.o','--whole-archive','d/libp.a','-o','t.'+n],capture_output=True,text=True)
        if q.returncode: o[n]='ERR '+q.stderr.strip().split('\n')[0][:90]; continue
        r=subprocess.run(['readelf','-sSW','t.'+n],capture_output=True,text=True).stdout.splitlines()
        idx=[l.split(']')[0].split('[')[1].strip() for l in r if ' .text.picked ' in l and 'PROGBITS' in l]
        o[n]=' '.join(sorted(l.split()[7] for l in r if len(l.split())==8 and l.split()[7].startswith('pick_') and idx and l.split()[6]==idx[0])) or '-'
    same=o['buster']==o['lld']
    bad+=not same; print(('  ' if same else '! ')+p.ljust(20),o)
print('differs from lld:',bad)
