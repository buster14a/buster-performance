import subprocess,os
W=os.environ['WF_SCRATCH']
rd=lambda c,e:open(f'{W}/args/{c}.{e}','rb').read()
D=['lines','define','short','long','with ()','empty','number','other','ifdef','ifndef','if','endif','else/elif','error?','undef','include','other dir','ended: stop','end of file','comment','slash','text','skips']
for c,ks in [('shell',[0]),('sqlite3',[0]),('radbin',[0]),('lua33',range(33)),('musl1336',range(0,1336,20)),('ctest220',range(0,220,5))]:
    fl=[x.decode() for x in rd(c,'flags').split(b'\0')[:-1]]; un=[x.decode() for x in rd(c,'units').split(b'\0')[:-1]]; cwd=rd(c,'cwd').decode() or '.'; T=[0]*32; calls=0
    for k in ks:
        r=subprocess.run([W+'/bin/cnt/buster-cc']+fl+[un[k],'-o','/dev/shm/x.o'],cwd=cwd,capture_output=True,text=True)
        v=[int(x) for x in r.stderr.strip().split('\n')[-1].split()]; T=[a+b for a,b in zip(T,(v[32:]+[0]*32)[:32])]; calls+=v[0]
    n=len(ks); print('%s, a file: handler calls %.0f;'%(c,calls/n),', '.join('%s %.0f'%(D[i],T[i]/n) for i in range(len(D))))
