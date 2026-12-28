# rows.py SEED SECONDS CC [ARGS]: tables of structures with braces left out, whose items are numbers or whole structures, against clang
import random,subprocess,sys,time,tempfile
seed,secs,drv=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3:]
R=random.Random(seed); D=tempfile.mkdtemp()
H='''int printf(const char*, ...);
typedef long I; typedef struct P { long x; int y; } P; typedef union U { int i; unsigned u; } U; struct Q { P a, b; int n; U u; }; struct R { struct Q q; P p[2]; };
enum { E1 = 1, E2 };
const P p0 = { 1, 2 }, p1 = { 3, 4 }; const P pa[3] = { { 5, 6 }, { 7, 8 }, { 9, 10 } }; const struct Q q0 = { { 11, 12 }, { 13, 14 }, 15, { 16 } }; const U u0 = { 17 }; const int n0 = 18; const long* const pn = &p0.x; const P* const pp = &p1;
'''
def num(d=0):
    r=R.random()
    if d>2 or r<.3: return str(R.randint(0,99))
    if r<.45: return '(I)%d'%R.randint(0,99)
    if r<.6: return '(%s %s %s)'%(num(d+1),R.choice('+-*|'),num(d+1))
    if r<.7: return R.choice(['n0','p0.x','pa[1].y','q0.b.x','u0.i','E2','(*pp).y','pp->x','*pn','(int)sizeof(P)','sizeof(struct Q)','(int)sizeof(p0)','-1','~3','__builtin_popcount(7)'])
    if r<.8: return '(%s ? %s : %s)'%(num(d+1),num(d+1),num(d+1))
    if r<.86: return '(P){ %s, %s }.y'%(num(d+1),num(d+1))
    if r<.92: return '_Generic(p0, P: %s, default: 1)'%num(d+1)
    return '(int)(%s)'%num(d+1)
def P(d=0):
    r=R.random()
    if d>2 or r<.3: return R.choice(['p0','p1','pa[%d]'%R.randrange(3),'q0.a','q0.b','*pp','(p1)','*&p0','((pa)[1])'])
    if r<.5: return '(P){ %s, %s }'%(num(),num())
    if r<.6: return '((struct P){ %s, %s })'%(num(),num())
    if r<.75: return '(%s ? %s : %s)'%(R.choice(['1','0','E1','(I)1','n0 > 3']),P(d+1),P(d+1))
    if r<.83: return '_Generic(%s, int: %s, long: %s, default: %s)'%(num(),P(d+1),P(d+1),P(d+1))
    if r<.9: return '__builtin_choose_expr(%d, %s, %s)'%(R.randint(0,1),P(d+1),P(d+1))
    return '(__typeof__(p0)){ %s, %s }'%(num(),num())
def item(t):
    if t=='P': return P() if R.random()<.5 else R.choice(['%s, %s','{ %s, %s }'])%(num(),num())
    if t=='U': return R.choice(['u0','(U){ %s }'%num(),'(U)3',num(),'{ %s }'%num()])
    if t=='Q':
        if R.random()<.2: return R.choice(['q0','(struct Q){ %s, %s, %s, %s }'%(item('P'),item('P'),num(),item('U')),'(1 ? q0 : q0)'])
        s='%s, %s, %s, %s'%(item('P'),item('P'),num(),item('U')); return s if R.random()<.7 else '{ %s }'%s
    return '%s, %s, %s'%(item('Q'),item('P'),item('P'))
end=time.time()+secs; n=bad=ref=0
while time.time()<end:
    s=H; m='int main(void) {\n'
    for k in range(3):
        t=R.choice(['P','Q','R']); c={'P':'P','Q':'struct Q','R':'struct R'}[t]; w=R.choice(['','static ','const '])
        s+='%s%s t%d[] = { %s };\n'%(w,c,k,', '.join(item(t) for _ in range(R.randint(1,5))))
        m+='printf("%%d:", (int)sizeof t%d); for (unsigned i = 0; i < sizeof t%d / 4; i++) { printf(" %%d", ((const int*)t%d)[i]); } printf("\\n");\n'%(k,k,k)
    open(D+'/a.c','w').write(s+m+'return 0; }\n')
    if subprocess.run(['clang','-w',D+'/a.c','-o',D+'/w'],capture_output=True).returncode: ref+=1; continue
    want=subprocess.run([D+'/w'],capture_output=True).stdout; n+=1
    q=subprocess.run(drv+['-c',D+'/a.c','-o',D+'/a.o'],capture_output=True,text=True)
    if q.returncode: got=('compiler %d %s'%(q.returncode,q.stderr[-190:])).encode()
    else:
        subprocess.run(['clang','-no-pie',D+'/a.o','-o',D+'/g'],capture_output=True); g=subprocess.run([D+'/g'],capture_output=True); got=g.stdout if g.returncode==0 else b'program %d'%g.returncode
    if got!=want:
        bad+=1; open('./rows-%d-%d.c'%(seed,bad),'w').write(s+m+'return 0; }\n')
        if bad<5: print('BAD',seed,bad,got[:260],b'|',want[:90])
print('seed',seed,'units',n,'refused by clang',ref,'bad',bad)
