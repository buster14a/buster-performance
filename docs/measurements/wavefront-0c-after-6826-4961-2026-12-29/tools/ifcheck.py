import subprocess,os,sys,collections
W=os.environ['WF_SCRATCH']; b=sys.argv[1]
rd=lambda c,e:open(f'{W}/args/{c}.{e}','rb').read()
F=collections.Counter()
for c,ks in [('lnk',[0]),('radbin',[0]),('raddbg',[0]),('shell',[0]),('sqlite3',[0]),('lua33',range(0,33,2)),('musl1336',range(0,1336,29)),('ctest220',range(0,220,4))]:
    fl=[x.decode() for x in rd(c,'flags').split(b'\0')[:-1]]; un=[x.decode() for x in rd(c,'units').split(b'\0')[:-1]]; cwd=rd(c,'cwd').decode() or '.'
    for k in ks:
        r=subprocess.run([W+'/bin/'+b+'/buster-cc']+fl+[un[k],'-o','/dev/shm/x.o'],cwd=cwd,capture_output=True)
        for l in r.stderr.decode('latin1').split('\n@@ '):
            if 'short' in l[:12]: F[(c,l.strip()[:300])]+=1
for (c,l),n in F.most_common(30): print(n,c,l)
print('disagreements',sum(F.values()))
