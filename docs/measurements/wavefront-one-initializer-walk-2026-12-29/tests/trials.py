# trials.py: expressions that hold an initializer and are tried as constants, typed or thrown away, many times in one unit
import subprocess,sys,itertools
S='/tmp/claude-0/s/848741719886/scratchpad/'; N=int(sys.argv[1]) if len(sys.argv)>1 else 300
P='''struct I { int p, q; }; union U { struct { int k; struct I i; }; long l; }; struct S { struct I a[4]; int b; union U u; const char* s; struct I* to; };
typedef int V __attribute__((vector_size(16))); int g(int); int g(int x) { return x; } int v = 2;
'''
I=['{ { [0 ... 1] = { x, 2 } }, 3 }','{ { [0 ... 1] = { g(x), [0 ... 0].q = 2 } }, 3 }'.replace('[0 ... 0]',''),'{ .a = { [1 ... 2] = { .q = x } }, 3 }','{ .b = 3, .a[0 ... 3].p = x }','{ { { x }, { x, x }, x }, 3, { .i = { x, 1 } } }','{ 1, 2, 3, 4, 5, x, 7, 8, 3, { { x, { 1 } } }, "abc" }',
 '{ .b = 3, .to = &(struct I){ x, x } }','{ .b = 3, .to = (struct I[]){ [0 ... 2] = { x, 1 }, { 2 } } }','{ .b = 3, .u.l = x, .u.i.p = x }','{ .b = 3, .a = { [0 ... 1] = { ({ struct I t[2] = { [0 ... 1] = { x } }; t[1].p; }) } } }','{ .b = 3, .s = "x", .a[1] = { 0.5 + x } }','{ .a[0 ... 1] = ((struct S){ { [0 ... 1] = { x, 2 } }, 3 }).a[1], .b = 3 }','{ .a[0 ... 1] = { 1, 2 }, .b = 3 }','{ .a[2 ... 3] = (struct I){ x, 1 }, .b = 3 }']
C={'size':'int a[(%s).b]; a[0] = 1; r += sizeof a + a[0];','static size':'r += sizeof(int[(%s).b]);','constant_p':'r += __builtin_constant_p((%s).b) * 0;','if':'if ((%s).b) r += 1;','?:':'r += (%s).b ? 4 : 5;','switch':'switch ((%s).b) { case 3: r += 7; }','&&':'r += x && (%s).b;','discard':'(void)(%s).b;','comma':'r += ((%s), 3);','sizeof':'r += sizeof((%s).a) + sizeof (%s);','typeof':'__typeof__((%s).u) t; t.l = 4; r += t.l;','generic':'r += _Generic((%s).b, int: 1, default: 2);','choose':'r += __builtin_choose_expr(1, (%s).b, 3);','index':'r += (%s).a[(%s).b - 2].p;','case':'switch (x) { case 1: r += (%s).b; }','loop':'for (int i = (%s).b; i < 5; i++) r += i;','atomic':'r += (volatile int){ (%s).b };'}
D=[(d,f) for d in sys.argv[2].split(',') for f in (['buster-cc'],['buster-opt','--wf-opt','-O2'])]
bad=0;tot=0
for (cn,c),(k,i) in itertools.product(C.items(),enumerate(I)):
    body=c.replace('%s','(struct S)'+i)
    src=P+'\n'.join('int f%d(int x) { int r = 0; %s return r; }'%(n,body) for n in range(N))+'\nint printf(const char*, ...); int main(void) { printf("%d %d", f0(1), f'+str(N-1)+'(2)); return 0; }\n'
    a='/dev/shm/tr%d'%k; open(a+'.c','w').write(src); w=subprocess.run(['gcc','-w',a+'.c','-o',a],capture_output=True,text=True)
    want=subprocess.run([a],capture_output=True,text=True).stdout if w.returncode==0 else 'refused'
    for d,f in D:
        tot+=1; r=subprocess.run([S+d+'/'+f[0],*f[1:],'-w','-c',a+'.c','-o',a+'.o'],capture_output=True,text=True)
        if r.returncode: got='refused: '+r.stderr.strip()[-150:]
        else: subprocess.run(['clang',a+'.o','-o',a],check=True); got=subprocess.run([a],capture_output=True,text=True).stdout
        if got!=want: bad+=1; print(cn,'|',i,'|',f[0],'| gcc',want,'| ours',got)
print(tot,'compiles',bad,'differ')
