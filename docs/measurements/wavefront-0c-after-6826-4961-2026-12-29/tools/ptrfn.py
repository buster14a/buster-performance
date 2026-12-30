#!/usr/bin/env python3
# ptrfn.py NEW BASE CLANG [CHECK]: pointers of depth 1 to 4 to functions with every kind of result, by typedef and spelled out, as members, parameters, results, objects and
# bit-field neighbours; sizes, offsets and values against clang, objects against BASE
import subprocess,sys,itertools,os
NEW,BASE,CLANG=sys.argv[1:4]; D='/dev/shm/uq/pf/'; os.makedirs(D,exist_ok=True)
RES=['_Bool','char','unsigned char','signed char','short','unsigned short','int','unsigned','long','unsigned long','long long','float','double','long double','__int128','_Complex double','struct S','struct S *','void','void *','char *','enum E','int *','_Bool *','V','const char *','volatile short']
def unit(r,params,spelled):
    o=['struct S { int a; char b; }; enum E { E0, E1 }; typedef int V __attribute__((vector_size(16))); int printf(const char *, ...); %s typedef FN *F; typedef F *G; typedef G *H; typedef H *I;'%({'arr':'typedef %s FN[3];'%r,'arr2':'typedef %s FN[2][5];'%r,'open':'typedef %s FN[];'%r,'plain':'typedef %s FN;'%r,'const':'typedef const %s FN;'%r,'atomic':'typedef _Atomic(%s) FN;'%r}.get(params) or 'typedef %s FN(%s);'%(r,params))]
    T=['F','G','H','I','F *','G *','H *','const G','G const *','F *const','volatile H'] if not spelled else ['%s (*%%s)(%s)'%(r,params),'%s (**%%s)(%s)'%(r,params),'%s (***%%s)(%s)'%(r,params),'%s (**%%s[3])(%s)'%(r,params),'%s (*const *%%s)(%s)'%(r,params)]
    d=lambda t,n: (t%n) if '%s' in t else t+' '+n
    chk=[]
    for i,t in enumerate(T):
        o.append('struct A%d { char c; %s; short s; %s; char e; }; struct B%d { %s; char c; }; union U%d { char c; %s; };'%(i,d(t,'m'),d(t,'n'),i,d(t,'m'),i,d(t,'m')))
        o.append('struct C%d { int a : 3; %s; unsigned b : 5; %s; };'%(i,d(t,'m'),d(t,'n')))
        chk+=['sizeof(struct A%d)'%i,'__builtin_offsetof(struct A%d, m)'%i,'__builtin_offsetof(struct A%d, s)'%i,'__builtin_offsetof(struct A%d, n)'%i,'__builtin_offsetof(struct A%d, e)'%i,'sizeof(struct B%d)'%i,'_Alignof(struct B%d)'%i,'sizeof(union U%d)'%i,'sizeof(struct C%d)'%i,'__builtin_offsetof(struct C%d, n)'%i]
        if '[3]' in t: continue
        o.append('__attribute__((noinline)) long p%d(long a, %s, int b, %s, char c, %s, long d, %s) { return a + b + c + d + (x == 0) * 2 + (y == 0) * 4 + (z == 0) * 8 + (w == 0) * 16; }'%(i,d(t,'x'),d(t,'y'),d(t,'z'),d(t,'w')))
        o.append('__attribute__((noinline)) long q%d(%s, %s) { return (long)x - (long)y; } long r%d(int k, void *v) { %s = v; return p%d(1, 0, k, x, 3, 0, 4, x) * 100 + q%d(x, 0) + q%d(0, k) + p%d(2.5f, (void *)0, k, 0, 3, (void *)0, 4, k); }'%(i,d(t,'x'),d(t,'y'),i,d(t,'x'),i,i,i,i))
    o.append('struct S fs; int main(void) { long v[] = { %s }; for (unsigned i = 0; i < sizeof v / sizeof *v; i++) printf("%%ld ", v[i]); %s printf("\\n"); return 0; }'%(', '.join(chk),' '.join('printf("%%ld ", r%d(-3, (void *)4096l));'%i for i,t in enumerate(T) if '[3]' not in t)))
    return '\n'.join(o)+'\n'
bad=n=0
for r,params,sp in [(r,p,s) for r in RES for p in ['void','int, char','','int, ...','arr','arr2','open','plain','const','atomic'] for s in [0,1] if not (s and p in ('arr','arr2','open','plain','const','atomic')) and not (r=='void' and p in ('arr','arr2','open','atomic'))]:
    n+=1; f=D+'u'; open(f+'.c','w').write(unit(r,params,sp)); X=['-Wno-int-conversion','-Wno-incompatible-pointer-types','-w']
    c=subprocess.run([CLANG]+X+[f+'.c','-o',f+'.clang'],capture_output=True,text=True)
    if c.returncode: print('clang refuses',r,params,sp,c.stderr[:200]); continue
    want=subprocess.run([f+'.clang'],capture_output=True,text=True).stdout; R=[]
    for w,b in (('new',NEW),('base',BASE)):
        p=subprocess.run([b]+X+['-c',f+'.c','-o',f+'.'+w+'.o'],capture_output=True,text=True)
        if p.returncode: R.append((w,p.stderr[:150])); continue
        subprocess.run([CLANG,f+'.'+w+'.o','-o',f+'.'+w],check=True); got=subprocess.run([f+'.'+w],capture_output=True,text=True).stdout
        if got!=want: R.append((w,'values',[i for i,(a,z) in enumerate(zip(want.split(),got.split())) if a!=z][:6]))
    same=os.path.exists(f+'.new.o') and open(f+'.new.o','rb').read()==open(f+'.base.o','rb').read()
    if R or not same:
        bad+=1; os.replace(f+'.c',D+'bad%d.c'%bad); print(r,'|',params,'|','spelled' if sp else 'typedef','|',R,'| same object' if same else '| other object')
print(n,'units,',bad,'with a difference')
