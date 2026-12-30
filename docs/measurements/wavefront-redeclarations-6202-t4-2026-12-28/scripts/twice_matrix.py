# A tag or an enumerator defined twice in one scope, for every pair of places where a definition can stand: refused; and with another name: taken.
# BINDIR [SHOW]
import subprocess,sys,tempfile,collections
from concurrent.futures import ThreadPoolExecutor
D=sys.argv[1]; SHOW=int(sys.argv[2]) if len(sys.argv)>2 else 3; W=tempfile.mkdtemp(dir='/dev/shm')
K={'struct':('struct Z { int k; }','struct %s { char c[3]; }','Z'),'union':('union Z { int k; }','union %s { char c[3]; }','Z'),'enumtag':('enum Z { A }','enum %s { B }','Z'),'enumerator':('enum { A }','enum { %s = 3 }','A')}
# places: @ is the definition, # a number of its own; F at file scope, B in a block
P={'decl':'@ v#;','ptr':'@ *v#;','alone':'@;' ,'typedef':'typedef @ t#;','init':'int v# = sizeof(@);','size':'int v#[sizeof(@)];','size2':'int v#[2][sizeof(@)];','assert':'_Static_assert(sizeof(@) != 0, "");',
 'enumval':'enum { e# = sizeof(@) };','bits':'struct w# { int b : sizeof(@); };','member':'struct w# { @ m; };','memsize':'struct w# { int m[sizeof(@)]; };','align':'_Alignas(sizeof(@) & 0) int v#;','typeof':'__typeof__(@) v#;','typeofx':'__typeof__(sizeof(@)) v#;',
 'cast':'int v# = (int)(__SIZE_TYPE__)(@ *)0;','desig':'int v#[90] = { [sizeof(@)] = 1 };','generic':'int v# = _Generic((@ *)0, default: 1);','offsetof':'int v# = __builtin_offsetof(struct { int a; @ b; }, b);','ptrto':'int (*v#)[sizeof(@)];','constp':'int v# = __builtin_constant_p(sizeof(@));','cond':'int v# = 1 ? 2 : sizeof(@);','dead':'int v# = 0 && sizeof(@);','lit':'int v# = sizeof((@ *[]){ 0 });','litin':'int v# = sizeof((int[]){ sizeof(@) });','attr':'int v# __attribute__((aligned(sizeof(@) & 0 ? 1 : 8)));','vec':'typedef int t# __attribute__((vector_size(sizeof(@) * 0 + 16)));',
 'arms':'int v# = __builtin_choose_expr(1, 2, sizeof(@));','compat':'int v# = __builtin_types_compatible_p(@, int);','fnret':'@ *g#(void);','fl':'int v#[(int)(sizeof(@) + 1.5)];','fl2':'int v#[(int)(1.5 + sizeof(@))];','fl3':'_Static_assert(1.5 + sizeof(@) > 0, "");','fl4':'enum { e# = (int)(2.5 * sizeof(@)) };','dbl':'double v# = 1.5 + sizeof(@);','cast0':'char *v# = (char *)0 + sizeof(@);','lit2':'long v#[] = { sizeof(@), 1, sizeof(int) };','big':'_Static_assert((sizeof(@) - 100 > 3) == 1, "");'}
B={'case':'switch (0) { case sizeof(@): ; }' ,'expr':'(void)sizeof(@);','ret':'if (0) return;','vla':'int v#[n + sizeof(@)];','fncall':'g(sizeof(@));'}; del B['case'],B['ret']
def units():
    out=[]
    for kn,(d1,d2,nm) in K.items():
        for scope in('file','block','list'):
            pl=dict(P) if scope!='list' else {'ptr':'@ *v#','size':'int v#[sizeof(@)]','row':'int (*v#)[sizeof(@)]','row2':'int v#[sizeof(@)][3]','typeof':'__typeof__(sizeof(@)) v#','fnp':'int (*v#)(int [sizeof(@)])','litin':'int v#[sizeof((int[]){ sizeof(@) })]','size3':'int v#[2][sizeof(@)]'}
            if scope=='block': pl.update(B)
            if kn=='enumerator': pl.pop('alone',0)
            for a,pa in pl.items():
                for b,pb in pl.items():
                    if (a in('member',) and 'alone'==0): continue
                    for bad in(1,0):
                        t1=pa.replace('@',d1).replace('#','1'); t2=pb.replace('@',d2%(nm if bad else nm+'2')).replace('#','2')
                        if scope=='file': u=t1+'\n'+t2
                        elif scope=='block': u='int g(int);\nvoid f(int n) {\n'+t1+'\n'+t2+'\n}'
                        else: u='int f(%s, %s)%s'%(t1,t2,' { return 0; }' if (len(a)+len(b))%2 else ';')
                        out.append((kn,scope,a,b,bad,u+'\n'))
    return out
def run(c): return subprocess.run(c,capture_output=True,text=True).returncode
def one(x):
    i,u=x; f=W+'/%d'%i; open(f+'.c','w').write(u[5]); return u,[run(c+['-std=gnu17','-w','-c',f+'.c','-o',f+'.o']) for c in(['clang'],['gcc'],[D+'/buster-cc'],[D+'/buster-opt','--wf-opt','-O2'])]
U=units()
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,enumerate(U)))
c=collections.Counter(); g=collections.defaultdict(list)
for u,r in R:
    v='invalid' if u[4] else 'valid'
    if r[0]!=r[1]: c['differ, '+v]+=1
    if u[4] and not(r[0] or r[1]): c['taken by both']+=1; continue
    if not u[4] and (r[0] or r[1]): c['control refused by one']+=1; continue
    c[v]+=1
    for k,n in((2,'cc'),(3,'opt')):
        if (r[k]!=0)!=bool(u[4]): c[n+' wrong on '+v]+=1; g[n,v,u[0],u[1]].append((u[2],u[3],r[:2],u[5]))
print(len(U),dict(c))
for k,v in sorted(g.items()): print(k,len(v),' '.join('%s-%s'%(x[0],x[1]) for x in v[:12])); [print('    ',x[2],x[3].replace('\n',' ')) for x in v[:SHOW]]
import shutil; shutil.rmtree(W,True)
