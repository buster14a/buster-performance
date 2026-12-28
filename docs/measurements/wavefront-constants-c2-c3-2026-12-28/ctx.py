# ctx.py SEED SECONDS DRIVER...: random integer constant expressions in each context, accepted and valued as clang does
import random,subprocess,sys,time,tempfile
seed,secs,drv=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3:]
R=random.Random(seed); D=tempfile.mkdtemp()
PRE='''int x; unsigned u; double d; unsigned char uc; unsigned long ul; float f; int fv(void); struct S { int a[2]; int b; }; union U { int i; float f; };
const int k4 = 4; const int kz = 0; static const long kl = 7; const struct S cs = { { 1, 2 }, 6 }; const int ca[3] = { 1, 2, 3 }; const union U cu = { 5 };
const double cd = 2.5; const int* const pk = &cs.b; const char ct[] = "abc"; const volatile int vk = 3; enum { E3 = 3 };
'''
LEAF=['u','d','uc','ul','f','0','1','2','3','5','-1','8','16','E3','k4','kz','kl','cs.b','cs.a[1]','cs.a[2]','ca[2]','ca[3]','cu.i','(int)cu.f','(int)cd','*pk','ct[1]-96','vk','x','fv()','sizeof(int)','sizeof(char[k4])','sizeof(char[x])','sizeof(int(*)[x])','_Alignof(long)',"'a'",'(int)2.5','(int)2.9f','1u','7ul','"abc"[1]','(int){ 3 }','((struct S){ { 1, 2 }, 5 }).b','(x = 1)','__builtin_popcount(7)','__builtin_strlen("ab")','__builtin_constant_p(x)','__builtin_constant_p(k4)','__builtin_constant_p(3)','__builtin_offsetof(struct S, b)','__builtin_offsetof(struct S, a[kz])','__builtin_types_compatible_p(int, long)','(1, 2)','E3']
def e(d):
    if d==0 or R.random()<.3: return R.choice(LEAF) if R.random()<.55 else R.choice(LEAF[:17]+['sizeof(int)'])
    r=R.random(); a=e(d-1); b=e(d-1)
    if r<.35: return '(%s %s %s)'%(a,R.choice('+ - * / % << >> < > <= >= == != & | ^'.split()),b)
    if r<.5: return '(%s %s %s)'%(a,R.choice(['&&','||']),b)
    if r<.65: return '(%s ? %s : %s)'%(a,b,e(d-1))
    if r<.7: return '(%s ?: %s)'%(a,b)
    if r<.78: return '%s%s'%(R.choice(['-','~','!','+','__extension__ ']),a)
    if r<.86: return '(%s)%s'%(R.choice(['int','char','unsigned','long','_Bool','unsigned char','double','__int128','short']),a)
    if r<.9: return '(%s, %s)'%(a,b)
    if r<.94: return '__builtin_choose_expr(%s, %s, %s)'%(a,b,e(d-1))
    if r<.97: return '_Generic(%s, int: %s, default: %s)'%(a,b,e(d-1))
    return '__builtin_constant_p(%s)'%a
CTX={
 'enum':'enum { A%d = %s }; long v%d = A%d;',
 'width':'struct W%d { unsigned a : %s; } w%d = { ~0u }; long v%d;',
 'extent':'char v%d[%s]; long y%d, z%d;',
 'assert':'_Static_assert(((%s) == (%s)) || 1, ""); ',
 'block':'unsigned long f%d(void) { static long s; char a[%s]; { enum { R = sizeof a }; s = R; } static long v%d = sizeof a; (void)%d; return s + v%d; }',
 'fixed':'unsigned long f%d(void) { static char a[%s]; return sizeof a + %d * 0; } long v%d;',
 'init':'unsigned long f%d(void) { char a[%s] = { 1 }; static long s = sizeof a; (void)%d; return s; } long v%d;',
 'case':'int f%d(int i) { switch (i) { case %s: return 1; } return 0; } long y%d, v%d;',
 'desig':'int v%d[] = { [%s] = 9 }; long y%d, z%d;',
 'align':'_Alignas(%s) char v%d; ',
 'null':'int* p%d; int v%d = _Generic(1 ? p%d : (void*)%s, int*: 1, void*: 2);',
}
def unit(i,c,x):
    t=CTX[c]
    if c in('assert',): return t%(x,x)
    if c=='align': return t%(x,i)
    if c=='null': return t%(i,i,i,x)
    if c=='enum': return t%(i,x,i,i)
    n=t.count('%')-1
    return t%((i,x)+(i,)*(n-1))
def run(cmd): return subprocess.run(cmd,capture_output=True,text=True)
def comp(c,src,out): open(D+'/a.c','w').write(PRE+src+'\n'); return run(c+['-c',D+'/a.c','-o',out])
CL=['clang','-std=gnu17','-w','-O0']
end=time.time()+secs; n=ok=bad=0; good=[]
def flush():
    global bad,good
    if not good: return
    src='\n'.join(unit(i,c,x) for i,(c,x) in enumerate(good)); h={}
    for nme,c in(('c',CL),('w',drv)):
        r=comp(c,src,D+'/%s.o'%nme)
        if r.returncode: print('BATCH fails',nme,r.stderr[:300]); good=[]; return
        s=run(['llvm-nm','-S',D+'/%s.o'%nme]).stdout; sy={}
        for l in s.splitlines():
            t=l.split()
            if len(t)==4 and t[2] in 'BD' and t[3][0] in 'vw' and t[3][1:].isdigit(): sy[t[3]]=(int(t[0],16),int(t[1],16),t[2].lower())
        open(D+'/m.c','w').write(('int printf(const char*,...); int fv(void){return 1;}\n'+''.join('extern char %s[];\n'%k for k in sy)+'int main(void){'+''.join('printf("%s ");for(int i=0;i<%d;i++)printf("%%02x",(unsigned char)%s[i]);printf(" %%d\\n",(int)((unsigned long)%s%%64));'%(k,min(v[1],64),k,k) for k,v in sorted(sy.items()))+'}'))
        k=run(['clang','-w','-no-pie',D+'/%s.o'%nme,D+'/m.c','-o',D+'/%s.x'%nme])
        if k.returncode: print('LINK',nme,k.stderr[:600]); good=[]; return
        h[nme]=(run([D+'/%s.x'%nme]).stdout.split('\n'),sy)
    for a,b in zip(h['c'][0],h['w'][0]):
        ka=a.split()
        if ka and (a.split()[:2]!=b.split()[:2] or h['c'][1][ka[0]][1]!=h['w'][1].get(ka[0],(0,-1))[1]):
            bad+=1; i=int(ka[0][1:])
            if h['c'][1][ka[0]][1]==0: bad-=1; continue
            print('VALUE',good[i][0],good[i][1],a[:60],b[:60])
    good=[]
while time.time()<end:
    c=R.choice(list(CTX)); x=e(R.randint(0,3)); s=unit(0,c,x); n+=1
    a=comp(CL,s,'/dev/null').returncode==0; w=comp(drv,s,'/dev/null'); b=w.returncode==0
    if a and b: good.append((c,x)); ok+=1
    if a!=b: bad+=1; print('REFUSED' if a else 'ACCEPTED',c,x,'|',w.stderr.strip().split('error: ')[-1][:90])
    if len(good)>=40: flush()
flush(); print('seed',seed,'cases',n,'both accept',ok,'differ',bad)
