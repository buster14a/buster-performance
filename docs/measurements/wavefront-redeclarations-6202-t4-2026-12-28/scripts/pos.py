# the same definition twice at equal token positions of a delayed body or list and of the file's text, legal and not
import subprocess,itertools
B='/root/t4/c19'; bad=0; n=0
late=['static inline int f%d(void) { %s return 0; }','static int f%d(int a[sizeof(struct L%d { int k; }) + (int)1.5]) { %s return 0; }','int f%d(void) { %s return 0; }']
defs=[('double d = 1.5 + sizeof(struct S { int k; });',0),('struct S { int k; }; double d = 1.5 + sizeof(struct S { int k; });',1),('enum { A }; double d = 1.5 + sizeof(enum { A });',1),('enum { A }; double d = 1.5 + sizeof(enum { C });',0),('_Static_assert(sizeof(struct S { int k; }) + 1.5 > 1, "");',0)]
file=[('double v%d = 1.5 + sizeof(struct S%d { int k; });',0),('_Static_assert(sizeof(struct S%d { int k; }) + 1.5 + %d > 1, "");',0),('struct S%d { int k; }; double v%d = 1.5 + sizeof(struct S%s { int k; });',1),('enum { E%d }; double w%d = 1.5 + sizeof(enum { F%s });',0)]
for pad in range(0,24,3):
    for l,(d,x),(t,y),order in itertools.product(late,defs,file,(0,1)):
        a=(l%((1,d) if l.count('%')==2 else (1,1,d))); b=t%((7,)*t.count('%')); p='int '+', '.join('p%d'%i for i in range(pad+1))+';'
        u='\n'.join([p,a,b] if order else [p,b,a])+'\nvoid *u(void) { return (void *)f1; }\n'; open('/tmp/bt/p.c','w').write(u); n+=1
        r=[subprocess.run(c+['-w','-c','/tmp/bt/p.c','-o','/tmp/bt/p.o'],capture_output=True).returncode for c in(['clang'],[B+'/buster-cc'],[B+'/buster-opt','--wf-opt','-O2'])]
        if len({bool(q) for q in r})!=1 or bool(r[0])!=bool(x or y): bad+=1; print(r,x,y,u) if bad<3 else 0
print(n,'units,',bad,'bad')
