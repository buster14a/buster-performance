import subprocess,os
W=os.environ['WF_SCRATCH']
rd=lambda c,e:open(f'{W}/args/{c}.{e}','rb').read()
K=['/* */','//','"','char','#','other']
for c,k in [('sqlite3',0),('shell',0),('radbin',0),('lnk',0),('raddbg',0),('lua33',3)]:
    fl=[x.decode() for x in rd(c,'flags').split(b'\0')[:-1]]; un=[x.decode() for x in rd(c,'units').split(b'\0')[:-1]]; cwd=rd(c,'cwd').decode() or '.'
    r=subprocess.run([W+'/bin/cnt/buster-cc']+fl+[un[k],'-o','/dev/shm/x.o'],cwd=cwd,capture_output=True,text=True); v=[int(x) for x in r.stderr.strip().split('\n')[-1].split()]
    print('%-8s windows %d, with an event %d: '%(c,v[25],v[24])+', '.join('%s %d/%d/%d'%(K[i],v[i],v[8+i],v[16+i]) for i in range(6)))
print('kind: all / closed in the window / and the last event there')
