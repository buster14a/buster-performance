# crashes.py SEED SECONDS NEW: units of nestfuzz.py that crash the compiler, or that it refuses and clang doesn't
import re,subprocess,sys,time
S='/tmp/claude-0/s/848741719886/scratchpad/'
seed,secs,new=sys.argv[1],float(sys.argv[2]),sys.argv[3]
src=open(S+'c4/nestfuzz.py').read(); i=src.index("C=collections.Counter()"); sys.argv=['x',seed,'60','b5',new]; g={}; exec(src[:i],g)
f='/dev/shm/x%s.c'%seed; t=time.time(); n=c=w=0
while time.time()-t<secs:
    s=g['gen'](g['P'](.75)); n+=1; open(f,'w').write(s)
    r=subprocess.run([S+new+'/buster-cc','-w','-c',f,'-o',f+'.o'],capture_output=True,text=True)
    if r.returncode<0 or 'Sanitizer' in r.stderr or 'runtime error' in r.stderr: c+=1; open('/dev/shm/crash-%s-%d.c'%(seed,c),'w').write(s); print('crash',seed,c,'unit',n,r.stderr[:200])
    elif r.returncode and subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',f],capture_output=True).returncode==0: w+=1; open('/dev/shm/wrong-%s-%d.c'%(seed,w),'w').write(s); print('refused',seed,w,r.stderr.split('\n')[0][-90:])
print(seed,n,'units',c,'crashes',w,'valid ones refused')
