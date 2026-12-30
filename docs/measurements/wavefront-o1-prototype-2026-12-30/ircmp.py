#!/usr/bin/env python3
# ircmp.py BASE NEW [LEVEL] [FILTER] [N]: the IR text behind B1 of both drivers for every unit. An alias class that changed is counted by
# (old -> new); any other difference is listed, N functions at most.
import sys,os,subprocess,re,collections
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/848741719886/scratchpad"; I="/tmp/wf-inputs"
exec(open(S+'/c4/cmpq.py').read().split("if flt:")[0].replace("base,new=[os.path.abspath(x) for x in sys.argv[1:3]]; which=sys.argv[3] if len(sys.argv)>3 else 'both'; flt=sys.argv[4] if len(sys.argv)>4 else ''",""))
base,new=sys.argv[1:3]; lvl=sys.argv[3] if len(sys.argv)>3 else '-O2'; flt=sys.argv[4] if len(sys.argv)>4 else ''; many=int(sys.argv[5]) if len(sys.argv)>5 else 40
U=[u for u in U if flt in u[0]]
NAMES={0:'any',1:'_Bool',2:'short',3:'int',4:'long',5:'long long',6:'__int128',7:'float',8:'double',9:'long double',10:'cf',11:'cd',12:'cld',13:'pointer'}
name=lambda n: NAMES.get(n,'record')
def run(d,u,k):
    o='/dev/shm/irc.%d.%s.o'%(os.getpid(),k)
    try:
        r=subprocess.run(['bash','-c','exec 9>&1; "$@" >/dev/null','x',d,*u[2],'--wf-opt',*lvl.split(),'-c',u[3],'-o',o],cwd=u[1],stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=60)
        return r.returncode,r.stdout,r.stderr.decode(errors='replace').strip().split('\n')[0]
    except subprocess.TimeoutExpired: return -99,b'','timeout'
    finally:
        if os.path.exists(o): os.unlink(o)
al=re.compile(rb' alias (\d+)')
def one(j):
    i,u=j; a=run(base,u,'%da'%i); b=run(new,u,'%db'%i)
    fns=a[1].count(b'\nfn @'); res={'fns':fns,'rc':(a[0],b[0]),'err':b[2] if b[0] else a[2],'alias':collections.Counter(),'odd':[],'same':a[1]==b[1],'where':{}}
    if a[1]!=b[1]:
        def split(t):
            d={}
            for x in t.split(b'\nfn @')[1:]:
                k=x.split(b'(')[0]; n=0
                while (k,n) in d: n+=1
                d[k,n]=x
            return d
        fa=split(a[1]); fb=split(b[1])
        for k in fa.keys()^fb.keys(): res['odd'].append((u[0],k[0].decode(),'only in the '+('base' if k in fa else 'new one')))
        for k in fa:
            if k not in fb: continue
            x=fa[k]; y=fb[k]
            if x==y: continue
            lx=x.split(b'\n'); ly=y.split(b'\n'); nm=x.split(b'(')[0].decode()
            odd=None
            if len(lx)!=len(ly): odd=(u[0],nm,'%d lines, %d'%(len(lx),len(ly)))
            for p,q in zip(lx,ly):
                if p==q: continue
                if al.sub(b'',p)==al.sub(b'',q):
                    m=al.search(p); n=al.search(q); k=(name(int(m[1])),name(int(n[1])))
                    if k==('record','record'): k=('record','another record')
                    res['alias'][k]+=1; res['where'].setdefault(k,(u[0],nm,p.decode().strip(),n[0].decode()))
                elif odd is None or len(odd)<4: odd=(u[0],nm,p.decode().strip()[:110],q.decode().strip()[:110]); break
            if odd: res['odd'].append(odd)
    return u,res
tot=collections.Counter(); al2=collections.Counter(); where={}; odd=[]; rcs=[]
with ThreadPoolExecutor(4) as ex:
    for u,r in ex.map(one,list(enumerate(U))):
        tot['units']+=1; tot['fns']+=r['fns']; tot['same']+=r['same']; al2+=r['alias']; odd+=r['odd']
        for k,v in r['where'].items(): where.setdefault(k,v)
        if r['rc'][0]!=r['rc'][1]: rcs.append((u[0],r['rc'],r['err'][:160]))
print('%d units, %d functions, %d units with the same text; %d exit codes differ; %d functions differ in more than an alias class'%(tot['units'],tot['fns'],tot['same'],len(rcs),len(odd)))
for k,v in al2.most_common(): print('%8d  %s -> %s   e.g. %s %s | %s |%s'%(v,*k,*where[k]))
for x in rcs[:20]: print('rc',*x)
for x in odd[:many]: print('odd',*x,sep=' | ')
