# random tables of rows with strings, labels and numbers, with many ranges and steps back. clang against a driver
import random,subprocess,sys,time,os
S='/tmp/claude-0/s/848741719886/scratchpad/'; seed=int(sys.argv[1]); D=sys.argv[2]; opt=len(sys.argv)>3; R=random.Random(seed); t0=time.time(); T='/dev/shm/lab%d'%seed; os.makedirs(T,exist_ok=True); n=bad=ref=0
P='int printf(const char*, ...); int o[4]; struct P { const char* s; int n; }; struct L { void* l; int n; }; struct D { int a[2]; int b; }; struct Q { struct P p[2]; int z; }; struct F { int n; char c[]; }; struct U { union { int i; const char* s; }; int n; }; struct B { _Bool t; int b : 3; const char* s; };\n#define S(p) ((p) ? (p) : "-")\n'
st=lambda: R.choice(['"%s"'%R.choice('abcdefgh')]*4+['0','&"xyz"[1]'])
num=lambda: str(R.randint(0,9))
def row(k,d=0):
    e=R.random()
    if e<.07: return '{ }'
    if k=='P': return R.choice(['{ %s, %s }'%(st(),num())]*5+['{ %s }'%st(),'{ .n = %s }'%num(),'{ .n = %s, .s = %s }'%(num(),st())])
    if k=='L': return R.choice(['{ &&%s, %s }'%(R.choice('xy'),num())]*4+['{ 0, %s }'%num(),'{ .n = %s }'%num(),'{ &o[%s] }'%R.choice('123'),'{ %s, %s }'%(st(),num())])
    if k=='D': return R.choice(['{ { %s, %s }, %s }'%(num(),num(),num())]*4+['{ { %s } }'%num(),'{ .b = %s }'%num(),'{ .a[1] = %s, %s }'%(num(),num())])
    if k=='Q': return R.choice(['{ { %s, %s }, %s }'%(row('P'),row('P'),num())]*3+['{ { %s } }'%row('P'),'{ .z = %s }'%num(),'{ { [0 ... 1] = %s }, %s }'%(row('P'),num()),'{ { [1] = %s, [0] = %s, %s } }'%(row('P'),row('P'),row('P'))])
    if k=='F': return '{ %s }'%num()
    if k=='U': return R.choice(['{ { %s }, %s }'%(num(),num()),'{ .s = %s, %s }'%(st(),num()),'{ { .s = %s }, %s }'%(st(),num())])
    return R.choice(['{ %s, %s, %s }'%(R.choice('01'),R.choice('0123'),st())]*3+['{ .s = %s }'%st()])
SH={'P':'printf("%s%d ", S(t[i].s), t[i].n);','L':'printf("%d:%d ", t[i].l == &&x ? 1 : t[i].l == &&y ? 2 : t[i].l == 0 ? 0 : t[i].l >= (void*)o && t[i].l < (void*)(o + 4) ? 3 : 4, t[i].n);','D':'printf("%d.%d.%d ", t[i].a[0], t[i].a[1], t[i].b);','Q':'printf("%s%d%s%d,%d ", S(t[i].p[0].s), t[i].p[0].n, S(t[i].p[1].s), t[i].p[1].n, t[i].z);','F':'printf("%d ", t[i].n);','U':'printf("%lx:%d ", (long)t[i].i & 15 * (t[i].n & 1), t[i].n);','B':'printf("%d%d%s ", t[i].t, t[i].b, S(t[i].s));'}
SH['U']='printf("%d ", t[i].n);'
while time.time()-t0<float(os.environ.get('SECS','40')):
    f=[]; N=40
    for j in range(N):
        k=R.choice('PPLLDQFUB'); its=[]
        for _ in range(R.choice([3,6,12,25])):
            q=''; e=R.random()
            if e<.18: q='[%d] = '%R.randint(0,14)
            elif e<.40: lo=R.randint(0,12); q='[%d ... %d] = '%(lo,lo+R.randint(0,4))
            its.append(q+row(k))
        cnt=R.choice(['','40']); auto=R.choice(['static ']*3+['static _Thread_local '] +['']*(k not in 'F'))
        f.append('void f%d(void) { %sstruct %s t[%s] = { %s }; %sfor (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) %s printf("\\n"); }'%(j,auto,k,cnt,', '.join(its),'if (o[0]) goto *t[0].l; x: o[1]++; y: o[2]++; ' if k=='L' else '',SH[k]))
    open(T+'/a.c','w').write(P+'\n'.join(f)+'\nint main(void) { '+' '.join('f%d();'%j for j in range(N))+' return 0; }\n')
    c=subprocess.run(['clang','-w','-c',T+'/a.c','-o',T+'/c.o'],capture_output=True,text=True)
    if c.returncode: ref+=1; print('clang refuses',c.stderr[:200]) if ref<3 else None; continue
    r=subprocess.run([S+D+'/'+('buster-opt' if opt else 'buster-cc'),*(['--wf-opt','-O2'] if opt else []),'-w','-c',T+'/a.c','-o',T+'/n.o'],capture_output=True,text=True)
    if r.returncode: print('REFUSED',r.stderr[:300]); bad+=1; continue
    w=[]
    for o in ('c','n'): subprocess.run(['clang',T+'/%s.o'%o,'-o',T+'/x'],check=True); w.append(subprocess.run([T+'/x'],capture_output=True,text=True).stdout.split('\n'))
    n+=N
    for j in range(N):
        g=w[1][j] if j<len(w[1]) else 'crash'
        if g!=w[0][j]:
            bad+=1
            if bad<4: print('DIFF',f[j][:900],'\n  clang',w[0][j],'\n  ours ',g)
print('seed',seed,n,'tables',bad,'wrong; clang refused',ref,'files')
