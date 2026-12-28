# deal.py TREE EDITS NUMBER...: for each --deal number, what each edit makes the optimizer do again: the parts whose bitcode differs from the clean
# split's, how many, their definitions' cost by presplit --report after the edit, and the largest. The last line of a number is the mean over the
# files, weighted by their lines.
import hashlib,os,re,subprocess,sys,concurrent.futures as f
tree,edits=sys.argv[1:3]; U=['main','main_unit_link','main_unit_executable','main_unit_dynamic']
O='--import 100 --anchor 24 --cohere 150000 --spread 2 --tests-optnone --report --deal'.split(); P=tree+'/build/cmake/znver5/codegen-tools/presplit'
def split(j):
    n,e,u=j; d='/dev/shm/d-%d-%d-%s-%s'%(os.getpid(),n,e,u); os.makedirs(d)
    r=subprocess.run([P,'%s/%s/%s.bc'%(edits,e,u),'8',d]+O+[str(n)],capture_output=True,text=True); assert r.returncode==0,r.stderr[-300:]
    h=[hashlib.sha256(open('%s/part%d.bc'%(d,i),'rb').read()).digest() for i in range(9)]; subprocess.run(['rm','-rf',d])
    return j,h,[int(x) for x in re.findall(r'part \d+: \d+ definitions, cost (\d+)',r.stderr)]+[0]
names=sorted(os.listdir(edits)); jobs=[(e,u) for e in names for u in U if os.path.exists('%s/%s/%s.bc'%(edits,e,u))]
for n in map(int,sys.argv[3:]):
    with f.ThreadPoolExecutor(4) as p: R={j[1:]:(h,c) for j,h,c in p.map(split,[(n,e,u) for e,u in jobs])}
    total=weight=big=0
    for e in names:
        if e=='clean': continue
        ch=[(R[e,u][1][i],u,i) for u in U if (e,u) in R for i in range(9) if R[e,u][0][i]!=R['clean',u][0][i]]
        cost,largest=sum(c for c,_,_ in ch),max([c for c,_,_ in ch] or [0])
        w=int(open('%s/%s/lines'%(edits,e)).read()) if os.path.exists('%s/%s/lines'%(edits,e)) else 0
        total+=w*cost; big+=w*largest; weight+=w
        print(n,e,'parts',len(ch),'cost',cost,'largest',largest)
    if weight: print(n,'MEAN cost %.0f largest %.0f'%(total/weight,big/weight),flush=True)
