# units with a typeof, _Atomic( ) or attribute in front of a `*` beside vector operators: all valid
import subprocess,itertools,sys
S='SCRATCH'; D=sys.argv[1]
P='typedef float V __attribute__((vector_size(N))); typedef int W __attribute__((vector_size(N))); int g(int); int h(V* p, int n);\nvoid f(V* x, W* w, void* out, int i, float s) { V a = *x, b = *x; W c = *w; (void)a; (void)b; (void)c;\n%s\n}\n'
T=['__typeof__(a * 0.5)','__typeof__(a * 0.5 + (float)0.25)','__typeof__(a)','__typeof__(V)','__typeof__(b + a * 2)','__typeof__(*x)','__typeof__(g)','__typeof__(int)','_Atomic(int)','__typeof__(a[0])','__typeof__((a))','__typeof__(s)']
F=['*(%T *)out = V1;','%T *q = out; a = V1; (void)q;','a = V1; *(%T *)out;','for (%T *q = out; i < 3; i++) a = V1;','(void)sizeof(%T *); a = V1;','a = V1 + (V)c; (void)(%T *)out;','a = i ? V1 : *(V*)(%T *)out;','a = ({ %T *q = out; (void)q; V1; });','a = (h((V*)(%T *)out, 2), V1);','%T *const *q = out, **r = out; (void)q; (void)r; a = V1 * *x;','a = V1 * sizeof(%T *) ;','a += *(V *)(%T *)out * 0.5;','a = V1; if (i) *(volatile %T *)out; else a = V1;']
V=['a * 0.5','a * 0.5 + (float)0.25','2 / a','a - 0.25 * b']
n=bad=dis=0
for N in ('16','128'):
    for t,f,v in itertools.product(T,F,V):
        src=(P%f.replace('%T',t).replace('V1',v)).replace('vector_size(N)','vector_size(%s)'%N); open(S+'/t/ln.c','w').write(src)
        c=subprocess.run(['clang','-fsyntax-only','-w',S+'/t/ln.c'],capture_output=True).returncode; r=subprocess.run([S+'/'+D,'-c','-w',S+'/t/ln.c','-o','/dev/null'],capture_output=True,text=True); n+=1
        if (c==0)!=(r.returncode==0):
            dis+=1
            if dis<9: print(c,r.returncode,(r.stderr+r.stdout).strip()[-90:],'|',src.split('\n')[2])
print(n,'units,',dis,'differ from clang')
