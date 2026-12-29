# forms.py TREE BINDIR [CLAUSES]: the pairs of diag/clauses.txt about names, with each function in every form in which a body is read differently
import re,subprocess,sys,tempfile,atexit,shutil,collections
from concurrent.futures import ThreadPoolExecutor
T,B=sys.argv[1:3]; W=tuple((sys.argv[3] if len(sys.argv)>3 else '6.7p3,6.2.1,6.7p4,6.7.2.3,6.8.4p3,6.8.5p5,6.5.1p2').split(','))
D=tempfile.mkdtemp(dir='/dev/shm'); atexit.register(shutil.rmtree,D,True)
FORMS={'plain':'','static':'static ','static inline':'static inline ','always_inline':'static inline __attribute__((always_inline)) ','noinline':'static __attribute__((noinline)) ','extern inline':'extern inline __attribute__((gnu_inline)) '}
units=[]
for l in open(T+'/src/samples/compiler/diag/clauses.txt'):
    f=l.rstrip('\n').split('|')
    if len(f)<5 or not f[0].startswith(W): continue
    for kind,u in (('invalid',f[3]),('valid',f[4])):
        u=u.replace('\\n','\n'); m=re.match(r'(?s)^(.*?)\b(int|void|long|char) (\w+)\(([^{;]*?)\) \{',u)
        if not m: continue
        pre,ret,name,ps=m.groups()
        if 'static' in pre[-12:] or 'inline' in pre[-12:]: continue
        n=0 if ps.strip() in ('','void') else ps.count(',')+1
        call=' %s zz(void) { %s%s(%s); }'%('void' if ret=='void' else 'int','' if ret=='void' else 'return ',name,', '.join(['0']*n))
        for fn,p in FORMS.items():
            for where in ('behind','twice','again'):
                t=pre+p+u[len(pre):]
                t+={'behind':call,'twice':call+call.replace('zz','zy'),'again':call+' int zx;'}[where]
                units.append((f[1],kind,fn,where,t+'\n'))
def run(c,t,k):
    open(D+'/%s.c'%k,'w').write(t); return subprocess.run(c+['-w','-c',D+'/%s.c'%k,'-o',D+'/%s.o'%k],capture_output=True,text=True)
def go(i):
    t=units[i][4]; return [run(c,t,'%d_%d'%(i,n)).returncode!=0 for n,c in enumerate((['clang'],['gcc'],[B+'/buster-cc'],[B+'/buster-opt','--wf-opt','-O2']))]
with ThreadPoolExecutor(4) as x: r=list(x.map(go,range(len(units))))
bad=collections.Counter(); ok=skip=0; shown=0
for u,v in zip(units,r):
    if v[0]!=v[1]: skip+=1; continue
    if v[2]!=v[0] or v[3]!=v[0]:
        bad[u[:3]]+=1
        if shown<4: shown+=1; print(v,u[:4],u[4].strip()[:300])
    else: ok+=1
print(len(units),'units,',skip,'where clang and gcc differ,',ok,'right in both drivers,',sum(bad.values()),'wrong'); [print('  ',k,n) for k,n in bad.most_common(12)]
