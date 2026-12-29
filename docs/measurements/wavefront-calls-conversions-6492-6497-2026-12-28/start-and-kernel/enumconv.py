# enumconv.py DRIVERS...: enums (plain, packed, negative, long, late, never complete) x conversions, accepted or refused as by clang
import subprocess,sys,os,itertools,concurrent.futures as cf
S=os.environ['S']; D=sys.argv[1:]
E={'plain':('','enum E { A, B };'),'packed':('','enum __attribute__((packed)) E { A, B };'),'packneg':('','enum __attribute__((packed)) E { A = -1, B };'),'packshort':('','enum __attribute__((packed)) E { A = 300, B };'),
'neg':('','enum E { A = -1, B };'),'long':('','enum E { A = 1L << 40, B };'),'late':('enum E;','enum E { A, B };'),'latepack':('enum E;','enum __attribute__((packed)) E { A = -1, B };'),'behind':('','enum E { A = -1, B } __attribute__((packed));'),'never':('enum E;','')}
U=['a = i;','a = p;','a = 0;','a = d;','a = s;','a = ea;','i = a;','p = a;','d = a;','s = a;','p = &a;','*q = a;','q = &a;','q = p;','p = q;','q = 0;','q = cp;','cp = q;','q = v;','v = q;','lp = q;','q = lp;','q = sp;','up = q;','q = up;','fp = f;','fp = g;','fq = f;','fq = g;','(*fp)(q);','(*fp)(p);','(*fp)(v);','(*fq)(a);','(*fq)(p);','(*fq)(i);','enum E x = p; (void)x;','enum E* x = p; (void)x;','enum E* x = &a; (void)x;','int* x = &a; (void)x;','signed char* x = &a; (void)x;','switch (a) { case 0: ; }','q = &q[1];','q = &ar[1];','q = ar;','p = ar;','struct { enum E m; } x = { p }; (void)x;','struct { enum E* m; } x = { p }; (void)x;','static enum E* x = &ga; (void)x;','static int* x = &ga; (void)x;','return a;','return p;','return q;']
R=['void','enum E','enum E*','int*','int']
L=[]
for k,(early,body) in E.items():
    for decls in (0,1):
        obj='extern enum E ga, ga2, gar[3]; ' if k=='never' else 'enum E ga, ga2, gar[3]; '
        proto='void f(enum E*); void g(enum E); '
        pre=(early+' '+proto+body+' ' if early and decls else early+' '+body+' '+proto)+obj+'struct S { int n; };\n'
        if decls and not early: continue
        for u in U:
            for r in (R if u.startswith('return') else ['void']):
                loc='extern enum E a, ea, ar[3];' if k=='never' else 'enum E a = 0, ea = 0, ar[3] = { 0 };'
                L.append(f'{pre}{r} t(int i, int* p, double d, struct S s, enum E* q, char* cp, long* lp, short* sp, unsigned* up, void* v, void (*fp)(enum E*), void (*fq)(enum E)) {{ {loc} {u} }}\n')
W=S+'/t/ec'; os.makedirs(W,exist_ok=True)
def one(i):
    fn=f'{W}/{i}.c'; open(fn,'w').write(L[i]); o=[subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',fn],capture_output=True,text=True).returncode!=0]
    e=''
    for d in D: x=d.split(); r=subprocess.run([f'{S}/{x[0]}',*x[1:],'-w','-c',fn,'-o','/dev/null'],capture_output=True,text=True); o.append(r.returncode!=0 if r.returncode in (0,1) else 'CRASH'); e=e or r.stderr
    os.unlink(fn); return i,o,e
bad=0
with cf.ThreadPoolExecutor(8) as ex:
    for i,o,e in ex.map(one,range(len(L))):
        if len(set(o))!=1:
            bad+=1
            print(o,L[i].split('\n')[0][:44],'|',L[i].split('ar[3]')[-1].strip()[:80])
print(len(L),'units',bad,'differ')
