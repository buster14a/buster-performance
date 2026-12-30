import subprocess,sys,time
S='/tmp/claude-0/s/848741719886/scratchpad/'; seed=sys.argv[1]; secs=float(sys.argv[2])
src=open(S+'c4/nestfuzz.py').read(); i=src.index("C=collections.Counter()"); sys.argv=['x',seed,'60','bc','bc']; g={}; exec(src[:i],g)
t=time.time(); n=b=0
while time.time()-t<secs:
    s=g['gen'](g['P'](.75)); n+=1; f=g['T']+'/u.c'; open(f,'w').write(s)
    for d in (['buster-cc'],['buster-opt','--wf-opt','-O2']):
        r=subprocess.run([S+'bc/'+d[0],*d[1:],'-w','-c',f,'-o',f+'.o'],capture_output=True,text=True)
        if r.returncode<0: b+=1; open('/dev/shm/abrt-%s-%d.c'%(seed,b),'w').write(s); print(d[0],r.returncode,r.stderr[:120])
print(seed,n,'random units,',b,'ended by a signal')
