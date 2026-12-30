# unread_rand.py BINDIR N SEED [SHOW]: random expressions, literals, statements and declarations in operands that nobody evaluates, with a slip now
# and then, against clang and gcc: both take it or both refuse it.
import random,subprocess,sys,os,tempfile,collections,atexit,shutil
from concurrent.futures import ThreadPoolExecutor
B,N,SEED=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); SHOW=int(sys.argv[4]) if len(sys.argv)>4 else 8
TAGS=int(os.environ.get('TAGS','1')); DECL={'int','unsigned','char','const','__auto_type','double','float','struct','typedef','enum','static','_Static_assert'}; D=tempfile.mkdtemp(dir='/dev/shm'); atexit.register(shutil.rmtree,D,True); SLIP=float(os.environ.get('SLIP','0.01'))
PRE='''typedef unsigned long size_t; typedef int V __attribute__((vector_size(16)));
struct P { int x, y; }; union U { int i; double d; char c[8]; }; struct Q { struct P p; union U u; const char *s; int b : 3; int a[4]; int (*f)(int); struct { int an; long bn; }; struct P r[2]; };
extern int gi; extern unsigned gu; extern long gl; extern double gd; extern float gf; extern char gc; extern _Bool gb; extern int *gp; extern const char *gs; extern void *gv; extern struct P sp, *pp; extern struct Q sq, *pq; extern union U un; extern int ga[5]; extern int gm[2][3]; extern V gV; extern int (*gf1)(int); extern enum E { E0, E1 = 5 } ge;
int f1(int); double f2(double, int *); struct P f3(struct P); void f0(void); int fv(const char *, ...); long fl(struct Q *, long);
'''
class G:
    def __init__(o,r): o.r=r; o.n=0; o.sc=[[]]
    def slip(o): return o.r.random()<SLIP
    def loc(o,t):
        c=[n for s in o.sc for (n,k) in s if k==t]; return o.r.choice(c) if c else None
    def e(o,t,d):
        r=o.r
        if o.slip(): t=r.choice(['int','dbl','ptr','rec','big','str','void'])
        if o.slip(): return 'nope'
        l=o.loc(t)
        if l and r.random()<0.3: return l
        if t=='int':
            if d<=0: return r.choice(['1','2','gi','gu','gl','gc','gb','ge','E1',"'a'",'7u','3L'])
            k=r.randrange(22); a=lambda:o.e('int',d-1)
            return ['(%s %s %s)'%(a(),r.choice(['+','-','*','/','%','&','|','^','<<','>>','<','==','&&','||']),a()) if k<4 else '',]+[] and '' or \
             ('(%s %s %s)'%(a(),r.choice(['+','-','*','&','|','^','<','==','!=','&&','||']),a()) if k<4 else
              '%s%s'%(r.choice(['-','~','!']),'(%s)'%a()) if k==4 else 'f1(%s)'%a() if k==5 else '%s[%s]'%(r.choice(['ga','gp','sq.a','pq->a','gm[1]']),a()) if k==6 else
              r.choice(['sp.x','pp->y','sq.p.x','pq->u.i','sq.b','pq->an','sq.r[1].y','un.c[2]','f3(sp).x']) if k==7 else '*%s'%o.e('ptr',d-1) if k==8 else
              '(%s ? %s : %s)'%(a(),a(),a()) if k==9 else '(%s)%s'%(r.choice(['int','char','unsigned long','_Bool','enum E']),'(%s)'%o.e(r.choice(['int','dbl','ptr']) if r.random()<.5 else 'int',d-1)) if k==10 else
              '(%s, %s)'%(o.e(r.choice(['int','dbl','void','rec']),d-1),a()) if k==11 else 'sizeof(%s)'%o.e(r.choice(['int','dbl','rec','big','ptr']),d-1) if k==12 else
              '((int[%s])%s)[%s]'%(r.choice(['','4']),o.arr(d-1),a()) if k==13 else '((struct P)%s).x'%o.rec(d-1) if k==14 else '(gi %s %s)'%(r.choice(['=','+=','|=']),a()) if k==15 else
              r.choice(['gi++','--gl','gc++','++*gp']) if k==16 else '__builtin_constant_p(%s)'%o.e(r.choice(['int','dbl','str']),d-1) if k==17 else '__builtin_choose_expr(%s, %s, %s)'%(r.choice('01'),a(),a()) if k==18 else
              'fl(%s, %s)'%('&'+'((struct Q)%s)'%o.big(d-1),a()) if k==19 else o.st(d-1) if k==20 else '(int)(%s - %s)'%(o.e('ptr',d-1),o.e('ptr',d-1)))
        if t=='dbl': return r.choice(['1.5','gd','gf','un.d','2.0f']) if d<=0 else r.choice([lambda:'(%s %s %s)'%(o.e('dbl',d-1),r.choice('+-*/'),o.e(r.choice(['int','dbl']),d-1)),lambda:'f2(%s, %s)'%(o.e('dbl',d-1),o.e('ptr',d-1)),lambda:'(double)(%s)'%o.e('int',d-1),lambda:'((double[]){ %s, %s })[0]'%(o.e('dbl',d-1),o.e('int',d-1))])()
        if t=='ptr': return r.choice(['gp','ga','&gi','gm[0]','&sp.x','sq.a']) if d<=0 else r.choice([lambda:'(%s + %s)'%(o.e('ptr',d-1),o.e('int',d-1)),lambda:'(int[])%s'%o.arr(d-1),lambda:'(int *)(%s)'%o.e(r.choice(['ptr','str']),d-1),lambda:'(%s ? %s : 0)'%(o.e('int',d-1),o.e('ptr',d-1)),lambda:'&%s[%s]'%(r.choice(['ga','gp']),o.e('int',d-1)),lambda:'&((struct P)%s).y'%o.rec(d-1)])()
        if t=='str': return r.choice(['gs','"abc"','sq.s','"a" "b"','un.c'])
        if t=='rec': return r.choice(['sp','*pp','sq.p','f3(sp)','sq.r[0]']) if d<=0 else r.choice([lambda:'(struct P)%s'%o.rec(d-1),lambda:'f3(%s)'%o.e('rec',d-1),lambda:'(%s ? %s : %s)'%(o.e('int',d-1),o.e('rec',d-1),o.e('rec',d-1))])()
        if t=='big': return r.choice(['sq','*pq']) if d<=0 else '(struct Q)%s'%o.big(d-1)
        return r.choice(['f0()','(void)0','(void)gi']) if d<=0 else '(void)(%s)'%o.e(r.choice(['int','rec','ptr']),d-1)
    def arr(o,d):
        r=o.r; k=r.randint(1,4); return '{ '+', '.join((r.choice(['[%d] = '%r.randint(0,3),'[1 ... 2] = ','[E0] = ']) if r.random()<.25 else '')+o.e(r.choice(['int','int','dbl']),d) for _ in range(k))+r.choice([',','',''])+' }'
    def rec(o,d):
        r=o.r
        if o.slip(): return '{ .nope = 1 }'
        return r.choice([lambda:'{ x: %s, y: %s }'%(o.e('int',d),o.e('int',d)),lambda:'{ 1, 2, %s, { x: %s } }'%(o.e('int',d),o.e('int',d)),lambda:'{ %s, %s }'%(o.e('int',d),o.e('int',d)),lambda:'{ .y = %s }'%o.e('int',d),lambda:'{ .y = %s, .x = %s }'%(o.e('int',d),o.e('int',d)),lambda:'{ %s }'%o.e('int',d),lambda:'{ 0 }',lambda:'{ .x = %s, %s }'%(o.e('int',d),o.e('dbl',d))])()
    def big(o,d):
        r=o.r; M={'p':lambda:r.choice([o.rec(d),o.e('rec',d)]),'u':lambda:r.choice(['{ %s }'%o.e('int',d),'{ .d = %s }'%o.e('dbl',d),'{ .c = "ab" }','un']),'s':lambda:o.e('str',d),'b':lambda:o.e('int',d),'a':lambda:o.arr(d),'f':lambda:r.choice(['f1','&f1','0','gf1']),'an':lambda:o.e('int',d),'p.y':lambda:o.e('int',d),'a[2]':lambda:o.e('int',d),'r[1].x':lambda:o.e('int',d),'r':lambda:'{ %s, %s }'%(o.rec(d),o.e('rec',d)),'u.c[1]':lambda:o.e('int',d)}
        ks=r.sample(list(M),r.randint(1,4)); return '{ '+', '.join('.%s = %s'%(k,M[k]()) for k in ks)+' }' if r.random()<.8 else '{ %s, %s, %s, %s, %s, %s }'%(o.rec(d),'{ %s }'%o.e('int',d),o.e('str',d),o.e('int',d),o.arr(d),'f1')
    def decl(o,d):
        r=o.r; o.n+=1; n='v%d'%o.n; t=r.choice(['int','int','dbl','ptr','rec','big','str']); c={'int':r.choice(['int','unsigned','char','const long','__auto_type']),'dbl':r.choice(['double','float']),'ptr':'int *','rec':'struct P','big':'struct Q','str':'const char *'}[t]
        k=r.random()
        if k<.12: s='int %s[] = %s;'%(n,o.arr(d)); t='ptr'
        elif k<.2: s='char %s[] = "xyz";'%n; t='str'
        elif k<.28: s='struct Q %s = %s;'%(n,o.big(d)); t='big'
        elif k<.34: s='struct P %s = %s;'%(n,o.rec(d)); t='rec'
        elif k<.4: s='typedef int T%s; T%s %s = %s;'%(n,n,n,o.e('int',d)); t='int'
        elif k<.45: s='enum { K%s = 3 }; int %s = K%s + %s;'%(n,n,n,o.e('int',d)); t='int'
        elif k<.5: s='static int %s = %s;'%(n,'gi' if o.slip() else r.choice(['1','E1 + 2','sizeof(int)','sizeof(gi)'])); t='int'
        elif k<.55 and c!='__auto_type': s='%s %s;'%(c.replace('const ',''),n)
        else: s='%s %s = %s;'%(c,n,o.e(t,d))
        o.sc[-1].append((n,t)); return s
    def stmt(o,d):
        r=o.r; k=r.randrange(19) if d>0 else r.randrange(3)
        if TAGS and r.random()<.15: return o.tag()+';'
        if k==16: return r.choice(['_Static_assert(sizeof(int) == 4, "a");','_Static_assert(E1 == 5, "b");','_Static_assert(%s, "c");'%('0' if o.slip() else '1')])
        if k==17: return 'switch (%s) { case 1: __attribute__((fallthrough)); case sizeof(int (*)(int, ...)) ... 10: case (int)sizeof(sp.x) - 1 ... 5: %s; }'%(o.e('int',d-1),o.e('int',d-1))
        if k==18: return 'if (%s) %s else if (%s) %s else %s'%(o.e('int',d-1),o.sub(d-1),o.tag() if TAGS else o.e('int',d-1),o.sub(d-1),o.sub(d-1))
        c=lambda:o.e(r.choice(['int','int','ptr','dbl']),d-1)
        if k<2: return o.e(r.choice(['int','dbl','ptr','void','rec']),d)+';'
        if k==2: return ';'
        if k==3: return 'if (%s) %s'%(c(),o.sub(d-1))+(' else %s'%o.sub(d-1) if r.random()<.5 else '')
        if k==4: return 'while (%s) %s'%(c(),o.sub(d-1,1))
        if k==5: return 'do %s while (%s);'%(o.sub(d-1,1),c())
        if k==6:
            o.sc.append([]); i=o.decl(d-1) if r.random()<.6 else o.e('int',d-1)+';'
            if i.count(';')!=1 or 'typedef' in i or 'static' in i: i='int i%d = 0;'%o.n; o.sc[-1]=[('i%d'%o.n,'int')]
            s='for (%s %s; %s) %s'%(i,c() if r.random()<.8 else '',o.e('int',d-1) if r.random()<.8 else '',o.sub(d-1,1)); o.sc.pop(); return s
        if k==7: return 'switch (%s) { case %s: %s break; case 2 + 5: ; default: %s }'%(o.e('int',d-1),r.choice(['1','E1 + 1','0 ? 9 : 3','8 ... 9']),o.stmt(d-1),o.stmt(d-1))
        if k==8: o.n+=1; return 'L%d: %s goto L%d;'%(o.n,o.stmt(d-1),o.n)
        if k==9: return 'return %s;'%o.e('int',d-1)
        if k in (10,11): return o.sub(d,brace=1)
        if k==12: return '__asm__("" : "=r"(gi) : "r"(%s));'%o.e('int',d-1)
        return o.decl(d-1)
    def tag(o):
        r=o.r; t=r.choice('ST'); o.n+=1
        return r.choice(['sizeof(struct %s { int a[%d]; })'%(t,o.n),'sizeof(struct %s)'%t,'sizeof(struct %s *)'%t,'sizeof(union %s *)'%t,'sizeof(union %s { int b; })'%t,'sizeof(enum %s { X%s = %d })'%(t,r.choice('AB'),o.n),'(int)X%s'%r.choice('AB'),'sizeof(enum { X%s = %d })'%(r.choice('AB'),o.n),'sizeof(int[sizeof(struct %s)])'%t])
    def bare(o,d):
        for _ in range(9):
            s=o.stmt(d) if d>0 else o.e('int',0)+';'
            if s.split(' ')[0].rstrip('*') not in DECL and not s.startswith(('L','struct','enum','union')): return s
        return ';'
    def sub(o,d,loop=0,brace=0):
        if not brace and o.r.random()<.45:
            o.sc.append([]); s=o.bare(d) if TAGS==0 or o.r.random()<.6 else o.tag()+';'; o.sc.pop(); return s
        o.sc.append([]); s='{ '+' '.join(o.stmt(d) for _ in range(o.r.randint(0,3)))+(o.r.choice([' break;',' continue;','']) if loop else '')+' }'; o.sc.pop(); return s
    def st(o,d):
        o.sc.append([]); s='({ '+' '.join(o.stmt(d) for _ in range(o.r.randint(0,4)))+' '+o.e('int',d)+'; })'; o.sc.pop(); return s
def unit(i):
    r=random.Random(SEED*1000003+i); g=G(r); d=r.randint(1,4); x=g.e(r.choice(['int','rec','big','ptr','dbl','int']),d); u=r.randrange(7)
    f=['int f(void) { return sizeof(%s); }','int f(void) { __typeof__(%s) *p = 0; return p == 0; }','int f(void) { return __builtin_constant_p(%s); }','int f(void) { return __builtin_choose_expr(1, 2, %s); }','static inline int g(void) { return sizeof(%s); } int f(void) { return g(); }','int f(void) { int a[sizeof(%s)]; return sizeof a; }','int f(int n) { if (n) return sizeof(%s) + 1; return _Alignof(__typeof__(gi)); }'][u]
    return PRE+f%x+'\n'
def one(i):
    t=unit(i); f='%s/%d.c'%(D,i); open(f,'w').write(t); r=[]
    for n,c in enumerate((['clang','-fbracket-depth=2000'],['gcc'],[B+'/buster-cc'],[B+'/buster-opt','--wf-opt','-O2'])):
        p=subprocess.run(['timeout','-s','KILL','20']+c+['-w','-std=gnu17','-c',f,'-o',f+'.%d.o'%n],capture_output=True,text=True); r.append((p.returncode==0,p.returncode,(p.stderr.split('\n')[0] if p.returncode else '')[-110:]))
    subprocess.run('rm -f %s*'%f,shell=True); return i,t,r
n=collections.Counter(); shown=collections.Counter()
with ThreadPoolExecutor(4) as ex:
    for i,t,r in ex.map(one,range(N)):
        if r[0][0]!=r[1][0]: n['differ']+=1; shown['x']+=1; (os.environ.get('DIFFER') and shown['x']<=6 and print('DIFFER',r[0][2],r[1][2])); continue
        n['valid' if r[0][0] else 'invalid']+=1
        for k,d in ((2,'cc'),(3,'opt')):
            if r[k][1] not in (0,1): n[d+' CRASH']+=1; print('CRASH',i,r[k])
            elif r[k][0]!=r[0][0]:
                w=d+(' missed' if r[k][0] else ' FALSE'); n[w]+=1; shown[w]+=1
                if shown[w]<=SHOW: print(w,i,r[k][2] or r[0][2],'\n    ',t.split('\n')[-2][:700])
print(N,'units',dict(n))
