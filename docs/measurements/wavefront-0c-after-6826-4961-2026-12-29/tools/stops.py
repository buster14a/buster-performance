import subprocess,os
W=os.environ['WF_SCRATCH']
rd=lambda c,e:open(f'{W}/args/{c}.{e}','rb').read()
L=['handle calls','name or ) before','define new','define again','undef none','undef defined','slow none','slow define','','','','','','','slow include','slow include_next','slow undef','slow pragma','slow line','','rounds','raw rounds','rounds with tokens','file end with tokens','file end without']
for c,k in [('shell',0),('sqlite3',0),('radbin',0),('lnk',0),('raddbg',0),('lua33',3),('musl1336',900)]:
    fl=[x.decode() for x in rd(c,'flags').split(b'\0')[:-1]]; un=[x.decode() for x in rd(c,'units').split(b'\0')[:-1]]; cwd=rd(c,'cwd').decode() or '.'
    r=subprocess.run([W+'/bin/cnt/buster-cc']+fl+[un[k],'-o','/dev/shm/x.o'],cwd=cwd,capture_output=True,text=True)
    v=[int(x) for x in r.stderr.strip().split('\n')[-1].split()]
    print(c,', '.join('%s %d'%(L[i],v[i]) for i in range(len(L)) if v[i] and L[i]))
    print('   raw tokens %d in %d windows; names of <=8 %d, <=24 %d, longer %d; distinct %d; tokens lowered %d'%(v[29],v[28],v[25],v[26],v[27],v[31],v[30]))
