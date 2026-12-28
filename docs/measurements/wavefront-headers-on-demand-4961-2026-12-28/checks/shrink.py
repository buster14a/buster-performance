# shrink.py BASE NEW UNIT... : TARGET=name in the environment: the smallest batch in which TARGET's object isn't the one alone
import os,subprocess,sys,shutil
base,new=sys.argv[1:3]; us=sys.argv[3:]; t=os.environ['TARGET']; d='/dev/shm/shrink'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
F=['-w','-c','-D__TIME__="12:34:56"','-D__DATE__="Dec 24 2026"']
R='/home/user/buster/src/samples/compiler'; idx={}
for r,_,fs in os.walk(R):
    for f in fs: idx.setdefault(f,os.path.join(r,f))
us=[idx[u] for u in us]; tp=idx[t]
subprocess.run([base]+F+[tp,'-o',d+'/alone.o']); ref=open(d+'/alone.o','rb').read(); o=f'{d}/{t[:-2]}.o'
def bad(l):
    if os.path.exists(o): os.remove(o)
    p=subprocess.run([new]+F+l,cwd=d,capture_output=True); return p.returncode==0 and os.path.exists(o) and open(o,'rb').read()!=ref
if not bad(us): print('no difference in this batch'); sys.exit(1)
j=0
while j<len(us):
    x=us[:j]+us[j+1:]
    if tp in x and bad(x): us=x
    else: j+=1
print(' '.join(us)); bad(us); shutil.copy(o,'/dev/shm/shrink/batch.o')
