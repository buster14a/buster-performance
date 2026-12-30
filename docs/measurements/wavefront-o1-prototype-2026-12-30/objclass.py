#!/usr/bin/env python3
# objclass.py BASE NEW LEVEL [FILTER]: the functions whose machine code differs, and whether only `xor %eax,%eax` in front of calls went
import sys,os,subprocess,re,collections
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/848741719886/scratchpad"; I="/tmp/wf-inputs"
exec(open(S+'/c4/cmpq.py').read().split("if flt:")[0].replace("base,new=[os.path.abspath(x) for x in sys.argv[1:3]]; which=sys.argv[3] if len(sys.argv)>3 else 'both'; flt=sys.argv[4] if len(sys.argv)>4 else ''",""))
base,new,lvl=sys.argv[1:4]; flt=sys.argv[4] if len(sys.argv)>4 else ''
U=[u for u in U if flt in u[0]]
def comp(d,u,o):
    try: return subprocess.run([d,*u[2],'--wf-opt',*lvl.split(),'-c',u[3],'-o',o],cwd=u[1],capture_output=True,timeout=20).returncode
    except subprocess.TimeoutExpired: return -99
fn=re.compile(r'^[0-9a-f]+ <(.*)>:$')
def dis(o):
    t=subprocess.run(['objdump','-d','-r','--no-show-raw-insn','-w',o],capture_output=True,text=True).stdout.split('\n'); d={}; k=None
    for l in t:
        m=fn.match(l)
        if m: k=m[1]; n=0
        if m:
            while (k,n) in d: n+=1
            cur=d[(k,n)]=[]
        elif k and '\t' in l:
            x=l.split('\t',1)[1].strip()
            if ' R_X86' in l or l.strip().startswith('R_X86'): x=x
            x=re.sub(r'\b[0-9a-f]+ <([^>+]*)(\+0x[0-9a-f]+)?>',lambda m:'<%s>'%m[1],x)
            x=re.sub(r'\t?\b[0-9a-f]+: R_',' R_',x)
            x=re.sub(r'(\.(rodata|data|bss|text|tdata|tbss)[\w.]*)[-+]0x[0-9a-f]+',r'\1',x)
            x=re.sub(r'0x[0-9a-f]+\(%rip\)','(%rip)',x)
            if not re.match(r'(nop|xchg +%ax,%ax|cs nopw|data16|int3)',x): cur.append(x)
    return d
xor=re.compile(r'(xor +%eax,%eax|mov +\$0x0,%eax)')
def one(j):
    i,u=j; a='/dev/shm/oc.%d.%da.o'%(os.getpid(),i); b=a[:-3]+'b.o'; res=[]
    try:
        ra=comp(base,u,a); rb=comp(new,u,b)
        if ra==0 and rb==0 and open(a,'rb').read()!=open(b,'rb').read():
            x=dis(a); y=dis(b); ks=[k for k in x if k in y and x[k]!=y[k]]
            for k in x.keys()^y.keys(): res.append((u[0],k[0],'only in '+('base' if k in x else 'new'),''))
            for k in ks:
                p=[l for l in x[k] if not xor.match(l)]; q=[l for l in y[k] if not xor.match(l)]
                p2=[re.sub(r'%\w+','%r',l) for l in p]; q2=[re.sub(r'%\w+','%r',l) for l in q]
                kind='xor' if p==q else 'xor+regs' if p2==q2 else 'other'
                first=next(((s,t) for s,t in zip(p,q) if s!=t),('',''))
                res.append((u[0],k[0],kind,'%d,%d insns | %s | %s'%(len(x[k]),len(y[k]),*first)))
            if not ks and not res: res.append((u[0],'-','no function differs',''))
        elif ra!=rb: res.append((u[0],'-','rc %d %d'%(ra,rb),''))
    finally:
        for f in (a,b):
            if os.path.exists(f): os.unlink(f)
    return res
c=collections.Counter(); L=[]
with ThreadPoolExecutor(4) as ex:
    for r in ex.map(one,list(enumerate(U))):
        for x in r: c[x[2]]+=1; L.append(x)
print(dict(c))
for x in L:
    if x[2] not in('xor',): print(*x,sep=' | ')
