import subprocess
S='/tmp/claude-0/s/459211951832/scratchpad'
for form in ('sizeof ','sizeof -','sizeof(','sizeof(1 + ','sizeof !','_Alignof(__typeof__(1 + ','sizeof(int) + sizeof -(char)'):
  for n in (7,8,9,62,63,120,250,253,254,255,256,257,1000,100000):
    close=')'*(form.count('(')-form.count(')'))
    row=[]
    for leaf in ('y','nope'):
        open('l.c','w').write('int y; int f(void) { return (int)sizeof(1 + '+form*n+leaf+close*n+'); }\n')
        for d in (['b2/buster-cc'],['b2/buster-opt','-O2']):
            r=subprocess.run([S+'/'+d[0],*d[1:],'-w','-c','l.c','-o','/dev/null'],capture_output=True,text=True); row.append((r.returncode,r.stderr.strip()[-62:] if leaf=='y' else ''))
    ok = row[0][0]==row[1][0] and row[2][0]==row[3][0]==1
    print('  ' if ok else '!!',form,n,row[0][0],row[2][0],row[0][1])
