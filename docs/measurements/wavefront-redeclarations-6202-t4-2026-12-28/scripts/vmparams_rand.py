# Random parameter lists whose types take the sizes of earlier parameters: prototypes and old-style definitions, plain, static, inline and expanded,
# each function returns the sizes and steps of all of them. Run and compared with clang and gcc.
import random,subprocess,sys,tempfile
from concurrent.futures import ThreadPoolExecutor
D,N,SEED=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); random.seed(SEED); W=tempfile.mkdtemp(dir='/dev/shm')
T=['int','char','short','double','long','struct S','const int','unsigned char','float']
def fn(k):
    ps=[('n','int n','%d'%random.randint(2,6))]; vm=[]; old=random.random()<.25
    for i in range(random.randint(2,8)):
        v='p%d'%i; r=random.random(); t=random.choice(T); sz=random.choice(['n','n + 1','n * 2']+(['sizeof *%s'%random.choice(vm)] if vm else [])+(['n + (int)sizeof(__typeof__(*%s)) %% 7'%random.choice(vm)] if vm else []))
        if r<.2: ps.append((v,'%s %s'%(random.choice(['int','char','long']),v),'%d'%random.randint(1,9)))
        elif r<.3: ps.append((v,'double %s'%v,'%d.5'%random.randint(1,9)))
        elif r<.55 or not vm: ps.append((v,'%s (*%s)[%s]'%(t,v,sz) if random.random()<.8 else '%s (*%s)[%s][%d]'%(t,v,sz,random.randint(2,3)),'0')); vm.append(v)
        else:
            q=random.choice(vm); f=random.choice(['__typeof__(*%s) *%s','__typeof__(%s) %s','__typeof__((*%s)[0]) (*%s)[n]','__typeof__(*%s) *const %s','__typeof__(char[sizeof *%s + 1]) *%s','__typeof__(%s + 1) %s','__typeof__(&*%s) %s'])
            if 'char[' in f or True: ps.append((v,f%(q,v),'0')); vm.append(v)
    hd=random.choice(['int','static int','static inline int','static inline __attribute__((always_inline)) int'])
    body='{ long r = 0; '+' '.join('r = r * 7 + sizeof *%s; r = r * 3 + ((char *)(%s + 1) - (char *)%s);'%(v,v,v) for v in vm)+' return (int)(r % 1000003); }'
    if old and all('double' not in p[1].split(' ')[0] and 'char p' not in p[1] for p in ps):
        order=ps[:]; random.shuffle(order); return '%s f%d(%s) %s; %s'%(hd,k,', '.join(p[0] for p in order),'; '.join(p[1] for p in ps),body),'f%d(%s)'%(k,', '.join('(void *)0' if p[2]=='0' else p[2] for p in order))
    return '%s f%d(%s) %s'%(hd,k,', '.join(p[1] for p in ps),body),'f%d(%s)'%(k,', '.join(p[2] for p in ps))
def unit(u):
    F=[fn(k) for k in range(6)]; return 'struct S { char c[5]; };\nint printf(const char *, ...);\n'+'\n'.join(f[0] for f in F)+'\nint main(void) { '+' '.join('printf("%%d ", %s);'%f[1] for f in F)+' return 0; }\n'
def run(c): return subprocess.run(c,capture_output=True,text=True)
def one(a):
    i,t=a; f=W+'/%d'%i; open(f+'.c','w').write(t); r=[]
    for k,c in enumerate((['clang'],['gcc'],[D+'/buster-cc'],[D+'/buster-opt','--wf-opt','-O2'])):
        q=run(c+['-std=gnu17','-w','-c',f+'.c','-o',f+'.o%d'%k])
        if q.returncode: r.append('NO '+q.stderr.split('\n')[0]); continue
        run(['clang',f+'.o%d'%k,'-o',f+'.x']); r.append(run(['timeout','-s','KILL','2',f+'.x']).stdout)
    return t,r
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,[(i,unit(i)) for i in range(N)]))
diff=sum(1 for t,r in R if (r[0][:2]=='NO')!=(r[1][:2]=='NO') or r[0][:2]!='NO' and r[0]!=r[1]); no=sum(1 for t,r in R if r[0][:2]=='NO' and r[1][:2]=='NO')
bad=[(t,r) for t,r in R if r[0][:2]!='NO' and r[0]==r[1] and (r[2]!=r[0] or r[3]!=r[0])]
for t,r in bad[:2]: print('BAD',r); print(t)
print(N,'units of 6 functions:',diff,'where clang and gcc differ,',no,'refused by both,',N-diff-no,'run alike,',len(bad),'bad'); import shutil; shutil.rmtree(W,True)
