# ovl.py BASE NEW: overloaded names in operands that aren't evaluated: refused as clang does, with the same size
import subprocess,sys,itertools
S='/tmp/claude-0/s/848741719886/scratchpad/'
PRE='''#define O __attribute__((overloadable))
char ov(int) O; double ov(double) O; struct R { char c[7]; } ov(char *) O; long ov(int, int) O;
int one(int) O;
int gone(int) O __attribute__((unavailable)); char gone(double) O;
int un(int) __attribute__((unavailable));
int i; double d; char *p; long l; float g; int (*fp)(int); char (*fc)(int); double (*fd)(double);
'''
A=['1','1.0','p','i, i','l','g','0','(void*)0','ov(1)','ov(1.0)','(ov)(p).c','nowhere','','i, i, i','ov','&i','i ? 1 : 2.0','fd(1)','sizeof(ov(p))']
E=[]
for f in ('ov','(ov)','(&ov)','((ov))','(&(ov))','one','(one)','gone','(gone)','un','(un)','(*ov)','(*one)'):
    for a in A: E.append('%s(%s)'%(f,a))
E+=['ov','&ov','*ov','one','&one','*one','&&one','(char (*)(int))ov','(int (*)(int))ov','(double (*)(double))&ov','(void)ov','(void*)ov','(long)ov','ov == ov','one == one','ov == fc','fc == ov','one == fp','(ov, 1)','(1, ov)','(one, 1)','(1, one)','i ? ov : ov','i ? one : one','i ? one : fp','fp = one','fc = ov','fc = &ov','ov + 1','one + 1','!ov','!one','-ov','ov.c','one.c','ov(p).c','ov(p).c[1]','(ov)(p).c[1]','ov(ov(ov(1)))','ov(ov(ov(1.0)))','(ov)((ov)((ov)(1)))','ov(ov(p))','_Generic(ov(1), char: 1, default: 2.0)','_Generic(ov, default: 2.0)','_Generic(&one, int (*)(int): 1.0, default: 2)','({ ov(1); })','({ ov; })','({ one; })','__builtin_choose_expr(1, ov(1.0), 1)','__builtin_choose_expr(1, ov, 1)(1)','ov[1]','one[1]','1[ov]','ov++','&ov(1)','un','gone','&un','ov ? 1 : 2','one ? 1 : 2','ov && 1','1 || ov','__extension__ ov(1)','(__typeof__(ov(1)))1','(__typeof__(one)*)0','sizeof ov(1)','sizeof(ov)(1)']
W=[('sizeof','int s = sizeof(%s);'),('typeof','int f(void) { __typeof__(%s) *q; return sizeof q; }'),('evaluated','int f(void) { return sizeof(%s) + 1; }')]
def run(c,src):
    r=subprocess.run(c+['-w','-c',src,'-o',src+'.o'],capture_output=True,text=True)
    if r.returncode: return ('no' if r.returncode==1 else 'CRASH',r.stderr.split('error: ')[-1].split('\n')[0][:80])
    o=subprocess.run(['llvm-objdump-23','-s','-j','.data','-j','.text',src+'.o'],capture_output=True,text=True).stdout
    return 'ok','' if 'evaluated' else o
import collections; C=collections.Counter()
for e in E:
    for w,t in W[:2]:
        f='/dev/shm/ov.c'; open(f,'w').write(PRE+t%e+'\n')
        c=run(['clang','-std=gnu17'],f); a,b=run([S+sys.argv[1]+'/buster-cc'],f),run([S+sys.argv[2]+'/buster-cc'],f)
        k='clang %s: base %s, new %s'%(c[0],a[0],b[0]); C[k]+=1
        if a[0]!=b[0] or (b[0]!=c[0] and a!=b): print('%-9s %-44s clang %s | base %s %s | new %s %s'%(w,e,c[0],a[0],a[1],b[0],b[1]))
        elif c[0]=='ok'==b[0] and w=='sizeof':
            n=subprocess.run(['clang','-w','-fsyntax-only','-xc','-'],input=PRE,text=True); 
            v=[subprocess.run(['llvm-objdump-23','-s','-j','.data','-j','.bss',f+'.o'],capture_output=True,text=True).stdout.split('\n')[4:5]]
            vs=[]
            for d in (['clang'],[S+sys.argv[2]+'/buster-cc']): subprocess.run(d+['-w','-c',f,'-o',f+'.o']); vs.append(subprocess.run(['llvm-objdump-23','-s','-j','.data',f+'.o'],capture_output=True,text=True).stdout.split('\n')[4:5])
            if vs[0]!=vs[1]: print('SIZE',e,vs)
for k,v in sorted(C.items()): print(v,k)
