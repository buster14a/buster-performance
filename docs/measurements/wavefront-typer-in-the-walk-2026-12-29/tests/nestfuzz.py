# nestfuzz.py SEED SECONDS MAIN NEW [-O2]: constants whose operands nest and declare, in every context of a function and of a file, against clang
import random,subprocess,sys,time,re,collections,tempfile
S='/tmp/claude-0/s/848741719886/scratchpad/'
seed,secs=int(sys.argv[1]),float(sys.argv[2]); O2='-O2' in sys.argv
D=[[S+x+('/buster-opt' if O2 else '/buster-cc'),'-w']+(['--wf-opt','-O2'] if O2 else []) for x in sys.argv[3:5]]
R=random.Random(seed); T=tempfile.mkdtemp(prefix='nf-',dir='/dev/shm')
P=lambda p:R.random()<p
def gen(infn):
    st={'n':0,'tags':[],'consts':[],'enums':[]}
    def tag():
        st['n']+=1; t='T%d'%st['n']; return t
    def C(n):
        k=R.random()
        if n<=0 or k<.2:
            L=['1','2','3','4','7','sizeof(int)','E3','__builtin_popcount(5)','__builtin_ctz(8)','__builtin_strlen("ab")']+st['enums'][-3:]*2+(st['consts'][-3:]*3 if P(.6) else [])
            return R.choice(L)
        a=C(n-1)
        if k<.36: return '(%s %s %s)'%(a,R.choice(['+','*','-','|','^','<','==','&&','||']),C(n-1))
        if k<.44: return '(%s ? %s : %s)'%(a,C(n-1),C(n-1))
        if k<.54: return '(int)sizeof(char[%s])'%pos(a)
        if k<.60: return '(int)sizeof((char[%s]){0})'%pos(a)
        if k<.66: return '(int)(1.5 * 2 + %s)'%a
        if k<.72: return '(__typeof__(%s))%s'%(a,C(n-1))
        if k<.78: return '_Generic((char(*)[%s])0, char(*)[3]: %s, default: %s)'%(pos(a),C(n-1),C(n-1))
        if k<.82: return '__builtin_types_compatible_p(char[%s], char[%s])'%(pos(a),R.choice(['3','4',pos(a)]))
        if k<.86: return '__builtin_choose_expr(%s, %s, %s)'%(a,C(n-1),C(n-1))
        if k<.93:
            t=tag(); st['tags'].append(t); return '(int)sizeof(struct %s { char m[%s]; short h; })'%(t,pos(a))
        if k<.96 and infn:
            t=tag(); return '(int)sizeof(({ struct %s { char m[%s]; } s, *p = &s; __typeof__(s) t; __typeof__(*p) u; t = u; t; }))'%(t,pos(a)) if P(.5) else '(int)sizeof(({ struct { char m[%s]; } s; __typeof__(s) t; t = s; t; }))'%pos(a)
        if k<.98: return '(int)_Alignof(struct { char c; char m[%s]; int i; })'%pos(a)
        return '(int)sizeof(*(1 ? (void*)((long)(%s) * 0l) : (int*)8))'%a
    def pos(a): return '(%s) %% 13 + 14'%a if '%' not in a[-6:] else a
    decl=[]; out=[]; n=0
    for i in range(R.randint(3,9)):
        n+=1; e=C(R.randint(1,4)); c=R.choice(['enum','static','init','const','field']+(['auto','case','assert','vla'] if infn else ['assert']))
        before=list(st['tags'])
        if c=='enum': decl.append('enum { A%d = %s };'%(n,e)); out.append('A%d'%n); st['enums'].append('A%d'%n)
        elif c=='static': decl.append('static char b%d[%s];'%(n,pos(e))); out.append('(int)sizeof(b%d)'%n)
        elif c=='init': decl.append('static int s%d = %s;'%(n,e)); out.append('s%d'%n)
        elif c=='const': decl.append(('' if infn else 'static ')+'const int k%d = %s;'%(n,e)); out.append('k%d'%n); st['consts'].append('k%d'%n)
        elif c=='field': decl.append('struct F%d { int f : (%s) %% 13 + 14; } f%d;'%(n,e,n)); out.append('(int)(f%d.f = -1, (unsigned)f%d.f >> 1)'%(n,n))
        elif c=='vla':
            v=R.choice(['x','x','__builtin_popcount(x)','__builtin_expect(x, 1)','__builtin_constant_p(x)','__builtin_abs(x)','sizeof(char[x + 1])','_Generic(x, int: x)','(int)sizeof(*(1 ? (char(*)[x])0 : 0))'])
            decl.append('char c%d[%s + (%s) %% 13 + 14];'%(n,v,e)); out.append('(int)sizeof(c%d)'%n)
        elif c=='auto': decl.append('char c%d[%s];'%(n,pos(e))); out.append('(int)sizeof(c%d)'%n)
        elif c=='case': decl.append('int w%d = 0; switch (%d) { case %s: w%d = 1; break; default: w%d = 2; }'%(n,R.randint(1,9),e,n,n)); out.append('w%d'%n)
        else: decl.append('_Static_assert((%s) || 1, "");'%e)
        for t in st['tags'][len(before):]:
            decl.append('struct %s v%s;'%(t,t)); out.append('(int)sizeof(v%s)'%t)
    body='\n'.join(decl); pr=' '.join('p(%s);'%o for o in out)
    head='enum { E3 = 3 };\nvoid p(int);\n'
    return head+('void f(int x) {\n%s\n%s\n}\n'%(body,pr) if infn else '%s\nvoid f(int x) { %s }\n'%(body,pr))
open(T+'/m.c','w').write('#include <stdio.h>\nvoid p(int x) { printf("%d ", x); }\nvoid f(int);\nint main(void) { f(1); return 0; }\n')
subprocess.run(['clang','-w','-c',T+'/m.c','-o',T+'/m.o'])
def run(c,src):
    try: r=subprocess.run(c+['-c',src,'-o',T+'/a.o'],capture_output=True,text=True,timeout=10)
    except subprocess.TimeoutExpired: return 'timeout',''
    if r.returncode: return ('refused' if r.returncode==1 else 'CRASH %d'%r.returncode),r.stderr.split('\n')[0].split('error: ')[-1][:100]
    subprocess.run(['clang','-w','-no-pie',T+'/m.o',T+'/a.o','-o',T+'/a.out'],capture_output=True)
    return 'ok',subprocess.run([T+'/a.out'],capture_output=True,text=True,timeout=10).stdout
C=collections.Counter(); t0=time.time(); shown=0
while time.time()-t0<secs:
    src=T+'/u.c'; s=gen(P(.75)); open(src,'w').write(s)
    c=run(['clang','-std=gnu17','-w'],src); m,n=run(D[0],src),run(D[1],src)
    k=lambda v:('right' if v==c else 'refused' if v[0]=='refused' else v[0] if v[0]!='ok' else 'WRONG') if c[0]=='ok' else ('refuses' if v[0]=='refused' else v[0] if v[0]!='ok' else 'accepts')
    key='clang %s: main %s, new %s'%(c[0],k(m),k(n)); C[key]+=1
    if k(m)!=k(n) or (c[0]=='ok' and k(n)!='right' and shown<4):
        shown+=1
        if shown<7: print('----',key,m[1][:90],'|',n[1][:90]); print(s)
print('seed',seed); [print('%6d %s'%(v,q)) for q,v in sorted(C.items())]
