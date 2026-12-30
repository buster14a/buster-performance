# newacc.py SEED SECONDS BASE NEW: units of nestfuzz.py that clang and BASE refuse and NEW takes, with both reasons
import subprocess,sys,time
S='/tmp/claude-0/s/848741719886/scratchpad/'; seed,secs,base,new=sys.argv[1],float(sys.argv[2]),sys.argv[3],sys.argv[4]
src=open(S+'c4/nestfuzz.py').read(); i=src.index("C=collections.Counter()"); sys.argv=['x',seed,'60',base,new]; g={}; exec(src[:i],g)
f=g['T']+'/n.c'; t=time.time(); n=0; k=0
def run(c): return subprocess.run(c+['-w','-c',f,'-o',f+'.o'],capture_output=True,text=True)
while time.time()-t<secs:
    s=g['gen'](g['P'](.75)); n+=1; open(f,'w').write(s)
    b=run([S+new+'/buster-cc']); 
    if b.returncode: continue
    a=run([S+base+'/buster-cc'])
    if not a.returncode: continue
    c=run(['clang','-std=gnu17'])
    if not c.returncode: continue
    d=run(['gcc','-std=gnu17']); k+=1
    e=[l for l in c.stderr.split('\n') if 'error' in l][0]; line=int(e.split(':')[1]); print('BASE',a.stderr.split('error:')[1].strip()[:90]); print('CLANG',e.split('error:')[1][:110],'| gcc rc',d.returncode,[l.split('error:')[1][:90] for l in d.stderr.split('\n') if 'error:' in l][:1]); print('   ',s.split('\n')[line-1][:260])
print(n,k)
