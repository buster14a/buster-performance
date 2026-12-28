# walk.py SEED SECONDS DRIVER...: functions of nested control statements, mostly without braces, against clang
import random,subprocess,sys,tempfile,time,os
seed,secs=int(sys.argv[1]),float(sys.argv[2]); D=[d.split() for d in sys.argv[3:]]; T=tempfile.mkdtemp(); R=random.Random(seed); t0=time.time(); n=bad=fns=0
def cond(): return R.choice(['x > %d'%R.randint(0,6),'(s & %d) != 0'%R.choice([1,2,4]),'i%d == x'%0 if 0 else 'x == %d'%R.randint(0,5),'1','0','s > %d'%R.randint(0,40),'y--','T(%d)'%R.randint(0,3)])
def st(d,loop,sw,void,lab):
    k=R.random()
    if d<=0 or k<.22:
        c=['s += %d;'%R.randint(1,9),'T(%d);'%R.randint(0,5),';','x++;','return%s;'%('' if void else ' T(s + x)'),'return%s;'%('' if void else ' T(%d)'%R.randint(0,99))]
        if loop: c+=['break;','continue;']
        elif sw: c+=['break;']
        if lab is not None: c+=['goto L%d;'%lab]
        return R.choice(c)
    if k<.42: return 'if (%s) %s'%(cond(),st(d-1,loop,sw,void,lab)) if R.random()<.5 else 'if (%s) %s else %s'%(cond(),blk(d-1,loop,sw,void,lab),st(d-1,loop,sw,void,lab))
    if k<.56: return 'while (G() && %s) %s'%(cond(),st(d-1,True,sw,void,lab))
    if k<.74: v='abcdefgh'[d]; return 'for (int %s = 0; G()%s; %s++, s += %s) %s'%(v,R.choice(['',' && %s < 4'%v]),v,v,st(d-1,True,sw,void,lab))
    if k<.80: return 'for (;; s++) if (!G()) %s else %s'%(R.choice(['break;','return%s;'%('' if void else ' T(5)')]),st(d-1,True,sw,void,lab))
    if k<.86: return 'do %s while (G() && %s);'%(st(d-1,True,sw,void,lab),cond())
    if k<.93: return 'switch (%s & 3) %s'%(R.choice(['x','s','y']),R.choice(['case 1: ','default: ','case 0: case 2: ','case 3: s++; '][:3])+st(d-1,loop,True,void,lab))
    return '{ %s %s }'%(st(d-1,loop,sw,void,lab),st(d-1,loop,sw,void,lab))
def blk(d,loop,sw,void,lab):
    s=st(d,loop,sw,void,lab); return s if not s.startswith(('if','for','while','switch')) and R.random()<.7 else '{ '+s+' }'
while time.time()-t0<secs:
    N=40; src='extern int T(int), G(void); extern int s;\n'; sig=[]
    for f in range(N):
        void=R.random()<.4; lab=f if R.random()<.15 else None
        body=' '.join(st(R.randint(1,5),False,False,void,lab) for _ in range(R.randint(1,2)))
        if lab is not None: body='L%d: s++; if (!G()) return%s; '%(f,'' if void else ' T(1)')+body
        if R.random()<.5: src+='%s f%d(int x, int y) { %s }\n'%('void' if void else 'int',f,body)
        else: src+='%s f%d(int x, int y) { %s%s }\n'%('void' if void else 'int',f,body,'' if void else ' return s;')
        sig.append(void)
    m='#include <stdio.h>\nint s, g, h; int T(int v) { h = h * 31 + v; return (h >> 3) & 1; } int G(void) { return g-- > 0; }\n'
    m+=''.join('%s f%d(int, int);\n'%('void' if v else 'int',i) for i,v in enumerate(sig))+'int main(void) { for (int x = 0; x < 6; x++) for (int y = 0; y < 3; y++) {\n'
    m+=''.join('s = x; h = y; g = 30; f%d(x, y); printf("%d %%d %%d %%d\\n", s, h, g);\n'%(i,i) if v else 's = x; h = y; g = 30; f%d(x, y); printf("%d %%d %%d %%d\\n", s, h, g);\n'%(i,i) for i,v in enumerate(sig))+'} return 0; }\n'
    open(T+'/a.c','w').write(src); open(T+'/m.c','w').write(m); subprocess.run(['clang','-w','-O1','-c',T+'/m.c','-o',T+'/m.o'],check=True)
    def out(cc):
        p=subprocess.run(cc+['-c',T+'/a.c','-o',T+'/a.o'],capture_output=True,text=True)
        if p.returncode: return 'REF '+p.stderr[:200]
        subprocess.run(['clang','-no-pie',T+'/m.o',T+'/a.o','-o',T+'/a'],check=True)
        try: return subprocess.run([T+'/a'],capture_output=True,text=True,timeout=3).stdout
        except subprocess.TimeoutExpired: return 'LOOP'
    a=out(['clang','-w','-O0']); n+=1; fns+=N
    # falling off a value function's end: only compare what clang -O0 and gcc -O0 agree on
    b=out(['gcc','-w','-O0']); A=a.split('\n'); B=b.split('\n')
    if len(A)!=len(B): continue
    for d in D:
        c=out(d); C=c.split('\n')
        w=[c[:200]] if len(C)!=len(A) else [(x,z) for x,y,z in zip(A,B,C) if x==y and z!=x]
        if w:
            bad+=1
            if isinstance(w[0],tuple):
                i=int(w[0][0].split()[0]); L=[l for l in src.split('\n') if ' f%d('%i in l][0]
                print('BAD',' '.join(d)[-30:],w[0],L[:400])
            else: print('BAD',' '.join(d)[-30:],w[0][:150]); open('%s/walk-%d-%d.c'%(os.path.dirname(os.path.abspath(sys.argv[0])),seed,n),'w').write(src)
print('seed',seed,'units',n,'functions',fns,'bad',bad)
