# Names that the unread parts of a _Generic or __builtin_choose_expr declare: used in a later association's type, and behind a string that an
# initializer unwraps. Values of `sizeof`s and of the bytes, at file scope and in a function, with a fresh name and with one that hides an outer one.
# BINDIR [SHOW]
import subprocess,sys,tempfile,itertools
from concurrent.futures import ThreadPoolExecutor
D=sys.argv[1]; SHOW=int(sys.argv[2]) if len(sys.argv)>2 else 3; W=tempfile.mkdtemp(dir='/dev/shm')
decls=[('enum { K = 3 }','K','enum { K = 40 };'),('struct T { char c[3]; }','(int)sizeof(struct T)','struct T { char c[40]; };'),('enum T { K = 3 }','K + (int)sizeof(enum T)','enum { K = 40 };')]
E=[]
for d,u,o in decls:
    E+=[(d,u,o,e) for e in(
     '_Generic(1, char: sizeof(@), int (*)[#]: 2, default: 3)','_Generic((int (*)[3])0, char: sizeof(@), int (*)[#]: 2, default: 9)','_Generic((int (*)[3])0, int (*)[#]: 2, char: sizeof(@), default: 9)',
     '_Generic((int (*)[3])0, char: sizeof(@), int (*)[#]: # + 1, default: 9)','_Generic((int (*)[3])0, default: sizeof(@), int (*)[#]: 5)','_Generic((char (*)[3])0, char: sizeof(@), int (*)[#]: 2, char (*)[#]: 6, default: 9)',
     '_Generic((int (*)(int (*)[3]))0, char: sizeof(@), int (*)(int (*)[#]): 2, default: 9)','_Generic(1, int (*)[sizeof(@)]: 4, int: #, default: 3)','_Generic(1, int (*)[sizeof(@)]: 4, int (*)[# + 90]: 5, default: 3 + #)',
     '_Generic((int (*)[3])0, char: _Generic(1, char: 1, default: sizeof(@)), int (*)[#]: 2, default: 9)','_Generic((int (*)[3])0, char: 1 ? 2 : (int)sizeof(@), int (*)[#]: 2, default: 9)','_Generic((int (*)[3])0, char: sizeof(((int[]){ sizeof(@) })), int (*)[#]: 2, default: 9)',
     '_Generic((__typeof__(sizeof(@)))0, char: 1, int (*)[#]: 2, unsigned long: #, default: 9)','_Generic((int (*)[3])0, char: __builtin_choose_expr(1, 2, sizeof(@)), int (*)[#]: 2, default: 9)')]
S=[]
for d,u,o in decls:
    S+=[(d,u,o,e) for e in(
     '_Generic(1, int: "xy", default: sizeof(@))','_Generic(1, char: sizeof(@), int: "xy")','__builtin_choose_expr(1, "xy", sizeof(@))','__builtin_choose_expr(0, sizeof(@), "xy")','(_Generic(1, int: ("xy"), default: sizeof(@)))',
     '_Generic(1, int: _Generic(1, int: "xy", default: 1), default: sizeof(@))','_Generic(1, int: _Generic(1, int: "xy", default: sizeof(@)), default: 0)','__builtin_choose_expr(1, _Generic(1, char: sizeof(@), default: "xy"), 0)','_Generic(1, int: __builtin_choose_expr(1, "xy", sizeof(@)), default: 0)',
     '_Generic((int (*)[3])0, char: sizeof(@), int (*)[#]: "xyz", default: "x")','_Generic(sizeof(@), char: 1, default: "xy")','__builtin_choose_expr(sizeof(@) > 90, 1, "xy")')]
def units():
    for d,u,o,e in E:
        e=e.replace('@',d).replace('#','('+u+')')
        for hid in(0,1,2,3):
            for form in range(7):
                p=['',o+'\n','int T; struct K { char c[40]; };\n','struct T; struct K;\n'][hid]
                if form==0: t=p+'int v = %s;\nint w = %s;\n'%(e,u); m='printf("%d %d\\n", v, w);'
                elif form==1: t=p+'int f(int *w) { int v = %s; *w = %s; return v; }\n'%(e,u); m='int w; int v = f(&w); printf("%d %d\\n", v, w);'
                elif form==2: t=p+'int f(int *w) { static int v = %s; *w = %s; return v; }\n'%(e,u); m='int w; int v = f(&w); printf("%d %d\\n", v, w);'
                elif form==3: t=p+'int f(int *w) { char v[%s]; *w = %s; return sizeof v; }\n'%(e,u); m='int w; int v = f(&w); printf("%d %d\\n", v, w);'
                elif form==4: t=p+'int f(int *w) { int v = sizeof(char[%s]); *w = %s; return v; }\n'%(e,u); m='int w; int v = f(&w); printf("%d %d\\n", v, w);'
                elif form==5: t=p+'char v[%s]; int w = %s;\n'%(e,u); m='printf("%d %d\\n", (int)sizeof v, w);'
                else: t=p+'int f(int *w) { __typeof__(%s) v = 0; *w = %s; return sizeof v; }\n'%(e,u); m='int w; int v = f(&w); printf("%d %d\\n", v, w);'
                yield t,m
    for d,u,o,e in S:
        e=e.replace('@',d).replace('#','('+u+')')
        for hid in(0,1,2,3):
            for form in range(10):
                p=['',o+'\n','int T; struct K { char c[40]; };\n','struct T; struct K;\n'][hid]
                V=['char v[] = %s;','static char v[] = %s;','char v[7] = %s;','const char *v = %s;','char v[] = { %s };'][form%5]%e
                sz='(int)sizeof v'
                if form<5: t=p+V+' int w = %s;\n'%u; m='printf("%%d %%d %%s\\n", %s, w, v);'%sz
                else: t=p+'int printf(const char *, ...); void f(void) { %s int w = %s; printf("%%d %%d %%s\\n", %s, w, v); }\n'%(V,u,sz); m='f();'
                yield t,m
def run(c): return subprocess.run(c,capture_output=True,text=True,errors='replace')
def one(x):
    i,(t,m)=x; f=W+'/%d'%i; open(f+'.c','w').write('int printf(const char *, ...);\n'+t+'int main(void) { %s return 0; }\n'%m); r=[]
    for k,c in enumerate((['clang'],['gcc'],[D+'/buster-cc'],[D+'/buster-opt','--wf-opt','-O2'])):
        q=run(c+['-std=gnu17','-w','-c',f+'.c','-o',f+'.o%d'%k])
        if q.returncode: r.append('NO '+q.stderr.split('\n')[0][-100:]); continue
        run(['clang',f+'.o%d'%k,'-o',f+'.x%d'%k]); r.append(run([f+'.x%d'%k]).stdout)
    return t,r
U=list(units())
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,enumerate(U)))
ok=[(t,r) for t,r in R if r[0][:2]!='NO' and r[0]==r[1]]; bc=[x for x in ok if x[1][2]!=x[1][0]]; bo=[x for x in ok if x[1][3]!=x[1][0]]; no=sum(1 for t,r in R if r[0][:2]=='NO' and r[1][:2]=='NO'); took=[x for x in R if x[1][0][:2]=='NO' and x[1][1][:2]=='NO' and x[1][2][:2]!='NO']
print(len(U),'units,',len(ok),'agreed,',no,'refused by both (taken',len(took),'), bad: cc',len(bc),'opt',len(bo))
seen=set()
for t,r in bc+bo:
    key=t.split(':')[0]+str(r[2:])[:30]
    if len(seen)<SHOW and t not in seen: seen.add(t); print(r,t)
import shutil; shutil.rmtree(W,True)
import collections,re
c=collections.Counter()
for t,r in bc:
    e=re.search(r'(_Generic|\(_Generic|__builtin_choose|sizeof\(\(\(int)',t); body=t[e.start():] if e else t; c[('file' if 'f(' not in t.split('=')[0] and 'void f' not in t else 'fn')+' | '+re.sub(r'(struct T|enum T|enum) \{[^}]*\}','@',body.split(';')[0]).replace('(K)','#').replace('((int)sizeof(struct T))','#').replace('(K + (int)sizeof(enum T))','#')[:110]]+=1
for k,v in sorted(c.items(),key=lambda x:-x[1])[:60]: print(v,k)
for t,r in took[:int(sys.argv[3]) if len(sys.argv)>3 else 0]: print('TAKEN',r[0][-60:],'|',t.replace('\n',' '))
