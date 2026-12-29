import subprocess,sys
S='/tmp/claude-0/s/848741719886/scratchpad/'; B='/home/user/buster/build/base/'
P='int printf(const char*, ...); typedef struct { } E; typedef struct { int a[0]; int b; } Z; typedef struct { E e; int b; } Y;\n'
G=[('E x[] = { { }, { }, { } };','sizeof x / 1 == 0 ? 0 : 9'),('E x[] = { [4] = { } };','0'),('int x[0] = { };','sizeof x'),('int x[] = { };','sizeof x'),('int x[0] = { 1 };','sizeof x'),
('Z x = { { }, 2 };','x.b'),('Z x = { { 1 }, 2 };','x.b'),('Z x = { 2 };','x.b'),('Z x = { 1, 2 };','x.b'),('Z x = { .a = { }, 3 };','x.b'),('Z x[] = { 1, 2, 3 };','sizeof x + x[0].b * 100 + x[1].b * 1000'),('Z x[] = { { { }, 5 }, { { }, 6 } };','sizeof x + x[1].b * 100'),
('Y x = { { }, 2 };','x.b'),('Y x = { 2 };','x.b'),('Y x[] = { { { }, 1 }, 2, 3 };','sizeof x'),('int x[2][0] = { { }, { } };','sizeof x'),('int x[][0] = { { }, { } };','sizeof x'),('int x[0][2] = { };','sizeof x'),('int x[][2] = { };','sizeof x'),
('struct { int n; int t[]; } x = { 1, { 2, 3 } };','x.n + x.t[1] * 10'),('struct { int n; int t[]; } x = { 1, { } };','x.n'),('struct { int n; int t[0]; } x = { 1, { 2, 3 } };','x.n'),('struct { int n; E t[]; } x = { 1, { { }, { } } };','x.n'),('char x[0] = "";','sizeof x'),('struct { char s[0]; int n; } x = { "", 4 };','x.n')]
T=[('file','%s int f(void) { return %s; }'),('static','int f(void) { static %s return %s; }'),('tls','_Thread_local %s int f(void) { return %s; }'),('auto','int f(void) { %s return %s; }')]
bad=0; wrong=0; acc=0
for d,e in G:
    for n,t in T:
        open('/dev/shm/z.c','w').write(P+t%(d,'(int)(%s)'%e)+'\nint main(void) { printf("%d", f()); return 0; }\n'); o=[]
        for c in (['clang'],['gcc'],[B+'buster-cc'],[S+"n2/buster-cc"],[B+'buster-opt','--wf-opt','-O2'],[S+"n2/buster-opt",'--wf-opt','-O2']):
            r=subprocess.run(c+['-w','-c','/dev/shm/z.c','-o','/dev/shm/z.o'],capture_output=True,text=True)
            if r.returncode: o.append('refused'); continue
            subprocess.run(['clang','/dev/shm/z.o','-o','/dev/shm/z'],check=True); x=subprocess.run(['/dev/shm/z'],capture_output=True,text=True); o.append(x.stdout if x.returncode>=0 else 'crash')
        if o[0]!='refused':
            acc+=1
            if not (o[0]==o[3]==o[5]): wrong+=1; print('WRONG',d,n,o)
        if 0: print('%-52s %-6s clang %-8s gcc %-8s | cc main %-8s now %-8s | opt main %-8s now %-8s'%((d,n)+tuple(o)))
print('accepted by clang',acc,'wrong',wrong)
