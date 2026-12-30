#!/usr/bin/env python3
# irfit.py DRIVER [LEVEL] [FILTER]: does the alias class of each access fit the type that it reads or writes?
import sys,os,subprocess,re,collections
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/848741719886/scratchpad"; I="/tmp/wf-inputs"
exec(open(S+'/c4/cmpq.py').read().split("if flt:")[0].replace("base,new=[os.path.abspath(x) for x in sys.argv[1:3]]; which=sys.argv[3] if len(sys.argv)>3 else 'both'; flt=sys.argv[4] if len(sys.argv)>4 else ''",""))
drv=sys.argv[1]; lvl=sys.argv[2] if len(sys.argv)>2 else '-O2'; flt=sys.argv[3] if len(sys.argv)>3 else ''
U=[u for u in U if flt in u[0]]
fits={1:{'i8'},2:{'i16'},3:{'i32'},4:{'i64'},5:{'i64'},6:{'i128'},7:{'f32'},8:{'f64'},9:{'f80','f128'},13:{'ptr'}}
ld=re.compile(r'%(\d+):(\w+) = (?:load|atomic\.load)\S* .* alias (\d+)'); st=re.compile(r'(?:store|atomic\.store)\S* %\d+, %(\d+) .* alias (\d+)'); df=re.compile(r'^\s*%(\d+):(\w+) =')
def one(j):
    i,u=j; o='/dev/shm/irf.%d.o'%i; c=collections.Counter(); ex={}
    r=subprocess.run(['bash','-c','exec 9>&1; "$@" >/dev/null','x',drv,*u[2],'--wf-opt',*lvl.split(),'-c',u[3],'-o',o],cwd=u[1],stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    if os.path.exists(o): os.unlink(o)
    for fn in r.stdout.decode(errors='replace').split('\nfn @')[1:]:
        ty={}
        for l in fn.split('\n'):
            m=df.match(l)
            if m: ty[m[1]]=m[2]
            m=ld.search(l); t=a=None
            if m: t,a=m[2],int(m[3])
            else:
                m=st.search(l)
                if m: t,a=ty.get(m[1],'?'),int(m[2])
            if a is None: continue
            c['accesses']+=1; c['any']+=a==0
            if a==0: c['ANY '+t]+=1; ex.setdefault('ANY '+t,(u[0],fn.split('(')[0],l.strip()))
            ok=a==0 or (a in fits and t in fits[a]) or a>=16
            if not ok:
                k='%s as %d'%(t,a); c[k]+=1; ex.setdefault(k,(u[0],fn.split('(')[0],l.strip()))
    return c,ex
c=collections.Counter(); ex={}
with ThreadPoolExecutor(4) as e:
    for a,b in e.map(one,list(enumerate(U))):
        c+=a
        for k,v in b.items(): ex.setdefault(k,v)
print('%d accesses, %d without a class (%.1f%%), %d whose class doesn\'t fit'%(c['accesses'],c['any'],100*c['any']/max(1,c['accesses']),sum(v for k,v in c.items() if k not in('accesses','any') and k[:4]!='ANY ')))
for k,v in c.most_common():
    if k not in ('accesses','any'): print('%7d  %s  %s'%(v,k,' | '.join(ex[k])))
