# shuffle.py BASE NEW SEED COUNT [FLAG...]: random batches of the sample units, objects against each unit alone by BASE
import os,subprocess,sys,random,shutil,time,concurrent.futures as cf
R=os.environ.get('TREE','/home/user/buster')+'/src/samples/compiler'; base,new,seed,count=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]); extra=sys.argv[5:]
d=f'/dev/shm/shuf.{seed}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/al')
us=[]
for r,_,fs in os.walk(R):
    if '/opt' in r[len(R):] and 'exec' not in r: pass
    us+=[os.path.join(r,f) for f in fs if f.endswith('.c')]
us.sort()
F=['-w','-c','-D__TIME__="12:34:56"','-D__DATE__="Dec 24 2026"']
def alone(t):
    i,u=t; o=f'{d}/al/{i}.o'
    p=subprocess.run([base]+F+(extra if os.environ.get('ALONE') else [])+[u,'-o',o],cwd=d,capture_output=True); return u,(open(o,'rb').read() if p.returncode==0 else None)
with cf.ThreadPoolExecutor(4) as p: al=dict(p.map(alone,enumerate(us)))
if os.environ.get('SELF'):
    base=new; ref=al
    with cf.ThreadPoolExecutor(4) as p: al=dict(p.map(alone,enumerate(us)))
    print('alone, base against new:',sum((ref[u] is None)!=(al[u] is None) for u in us),'other exits,',' '.join(os.path.basename(u) for u in us if ref[u] is not None and al[u] is not None and ref[u]!=al[u]))
good=[u for u in us if al[u] is not None]
print(len(us),'units,',len(good),'compile alone',flush=True)
rnd=random.Random(seed); bad=0; from collections import Counter; C=Counter(); t0=time.time(); done=0
def batch(k):
    r=random.Random(seed*100003+k); n=r.choice((3,5,8,12,20,40)); pick=[]; names=set()
    while len(pick)<n:
        u=r.choice(good); b=os.path.basename(u)
        if b not in names: names.add(b); pick.append(u)
    if r.random()<.5: pick+=pick[:n//2]
    w=f'{d}/b{k}'; os.makedirs(w)
    p=subprocess.run([new]+F+extra+pick,cwd=w,capture_output=True,text=True); msg=''
    if p.returncode: msg=f'exit {p.returncode} {p.stderr[-200:]}'; C.update([p.stderr.strip()[-110:]])
    else:
        diff=[u for u in set(pick) if open(f'{w}/{os.path.basename(u)[:-2]}.o','rb').read()!=al[u]]
        if diff: C.update(os.path.basename(x) for x in diff)
        if diff: msg='differ: '+' '.join(os.path.basename(x) for x in diff[:4])
    shutil.rmtree(w); return k,msg,pick
with cf.ThreadPoolExecutor(4) as p:
    for k,msg,pick in p.map(batch,range(count)):
        done+=1
        if msg:
            bad+=1
            if bad<4: print(k,msg,'\n   ',' '.join(os.path.basename(x) for x in pick)[:4000],flush=True)
print(f'seed {seed}: {done} batches, {bad} bad, {time.time()-t0:.0f} s', dict(C.most_common(12))); shutil.rmtree(d)
