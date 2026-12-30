# headfuzz.py DIR : every store with every statement head in front of it, against clang (accept or refuse); buster-opt -O2 must not fall to -O0 where main doesn't
import sys,subprocess,itertools,glob,os,concurrent.futures as F
S=os.environ['S']; D=sys.argv[1]; REF=sys.argv[2] if len(sys.argv)>2 else None; CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
H='typedef struct { int x; const int c; } T; typedef const int CI; struct L { const int* cat[6]; int v[6]; const T* t; int const k[2]; }; struct L def; const int* get(int, int); int gi(int); const int* gp; int* const cp = 0; CI ci; int a[8]; T tt; const struct L cl; struct L* pl;'
heads=['','for (int i = 0; i < 6; i++) ','for (int i = 0, j = 1; i < j; i++) ','for (T i = { 0 }; i.x < 6; i.x++) ','for (const int* i = gp; i; i = 0) ','for (register int i = 0; i < 6; i++) ','for (int (*i)[2] = 0; i; ) ','for (CI i = 0; i < 1; ) ','for (struct { int z; } i = { 0 }; i.z < 6; i.z++) ','for (; i; ) ','for (i = 0; i < 6; i++) ','for (int k = (int)i; k < 2; k++) ','if (i) ','if (i) ; else ','while (i) ','while ((int)i) ','switch (i) case 1: ','switch ((int)i) default: ','do ','if ((T*)0) ','for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) ','L1: ','{ int i = 0; } ','{ } ','{ (void)(int)i; } ','(void)i; ','if (sizeof(int)) ','while (sizeof(T)) ','for (int i = sizeof(int); i < (int)sizeof(T); i++) ']
stores=['def.cat[1] = get(1, 2)','def.cat[i_] = gp','def.v[1] = 3','*gp = 1','*def.cat[1] = 1','def.k[1] = 1','def.t->x = 1','cp = 0','*cp = 1','ci = 1','*(int*)gp = 1','*(const int*)a = 1','(a)[1] = 2','(*pl).v[1]++','++pl->k[1]','++pl->v[1]','tt.x = 1','tt.c = 1','tt = tt','cl.v[1] = 1','*cl.cat[1] = 1','cl.t = 0','(gp) = get(1, 1)','*&a[1] = 2','&a[1]','&gi(1)','*(a + 1) = 1','(gp)++','(*gp)++','--*(int*)gp','gi(1) = 2','(int)a[1] = 2','a[1] += 2','a = 0','*a = 1','pl->t = &tt','-a[1] = 1','*(T*)&tt = tt','((T*)&tt)->x = 1','((const T*)&tt)->x = 1','(a[1]) = 1, ci = 2','a[1] = a[2] = 3','a[1] = ci = 3']
def one(q):
    n,h,s=q; s=s.replace('i_','(i & 3)')
    body=f'{h}{s};'+(' while (0);' if h=='do ' else '')
    if h=='L1: ': body+=' if (0) goto L1;'
    p=f'{S}/headf/u{n}'; open(p+'.c','w').write(f'{H}\nint fn(int i) {{ {body} return 0; }}\n')
    r=[subprocess.run([CL,'-std=gnu17','-w','-fsyntax-only',p+'.c'],capture_output=True,text=True)]
    for d,o in (('buster-cc',[]),('buster-opt',['-O2','--opt-report'])): r.append(subprocess.run([f'{D}/{d}','-w',*o,'-c',p+'.c','-o',p+'.o'],capture_output=True,text=True))
    ref=subprocess.run([f'{REF}/buster-opt','-w','-O2','--opt-report','-c',p+'.c','-o',p+'.r'],capture_output=True,text=True) if REF else None
    e=[x.returncode for x in r]; bad=len(set(1 if x else 0 for x in e))>1
    fall=ref is not None and e[2]==0 and ref.returncode==0 and ("takes -O0" in r[2].stderr) and "takes -O0" not in ref.stderr
    return bad,fall,e,body,r[1].stderr[:120],r[2].stderr[-160:]
os.makedirs(S+'/headf',exist_ok=True); Q=[(n,h,s) for n,(h,s) in enumerate(itertools.product(heads,stores))]
b=f=0
with F.ThreadPoolExecutor(4) as X:
    for bad,fall,e,body,m1,m2 in X.map(one,Q):
        b+=bad; f+=fall
        if (bad or fall) and "(const int*)a = 1" not in body: print('BAD' if bad else 'FALL',e,body,'|',m1.strip().split('error:')[-1],'|',m2.strip()[-110:])
print(len(Q),'units',b,'differ from clang',f,'fall to -O0 alone')
