# initconv.py DRIVERS...: values x element types x forms of an initializer, static and automatic: accepted or refused as by clang
import subprocess,sys,os,concurrent.futures as cf,itertools
S=os.environ['S']; D=sys.argv[1:]
PRE='struct A { int a; }; struct B { long b[3]; }; union U { int* p; long l; }; int gi, gj[4]; long gl; char gc[4]; struct A ga; int f0(void); int f1(int); void vf(void); void* gv; int* gp; double gd; enum E { E0, E1 };\n'
T=['int*','long*','char*','void*','const char*','int**','int(*)(void)','int(*)(int)','_Bool','int','double','struct A*','unsigned char']
V=['0','1','5','E0','E1','(void*)0','(int*)0','(long*)0','&gi','&gl','gj','gc','"s"','L"w"','&gj','f0','f1','&f0','&ga','1.5','0.0','(char*)5','(int)0.0','-1','sizeof(int)',"'a'","'\\0'",'&gj[1]','(void*)&gi','&"s"']
def decl(t,n): return t.replace('(*)','(*%s)'%n) if '(*)' in t else f'{t} {n}'
F=[lambda t,v:f'%s {decl(t,"x")} = {v};', lambda t,v:f'%s {decl(t,"x")} = {{ {v} }};', lambda t,v:f'%s {decl(t,"x[2]")} = {{ {v} }};',
 lambda t,v:f'%s {decl(t,"x[12]")} = {{ {", ".join([v]*12)} }};', lambda t,v:f'%s struct {{ {decl(t,"m")}; int n; }} x = {{ {v}, 2 }};', lambda t,v:f'%s struct {{ int n; {decl(t,"m")}; }} x = {{ .m = {v} }};',
 lambda t,v:f'%s struct {{ {decl(t,"m")}; int n; }} x[6] = {{ {", ".join(["{ "+v+", 1 }"]*6)} }};', lambda t,v:f'%s struct {{ {decl(t,"m")}; int n; }} x[4] = {{ {", ".join([v+", 1"]*4)} }};',
 lambda t,v:f'%s struct {{ int k; struct {{ {decl(t,"m")}; }} in[2]; }} x = {{ 1, {v}, {v} }};', lambda t,v:f'%s {decl(t,"x[8]")} = {{ [1 ... 5] = {v} }};', lambda t,v:f'%s struct {{ const char* s; {decl(t,"m")}; }} x[3] = {{ {{ "a", {v} }}, {{ "b", {v} }}, {{ "c", {v} }} }};',
 lambda t,v:f'%s union {{ {decl(t,"m")}; int z[4]; }} x = {{ {v} }};', lambda t,v:f'%s {decl(t,"x[2][3]")} = {{ {{ {v}, {v} }}, {{ {v} }} }};']
P=['', 'static','fs','fl','lit']
U=[]
for t,v,f,p in itertools.product(T,V,F,P):
    b=f(t,v)
    if p in ('','static'): u=(b%p)
    elif p=='fs': u='void h(void) { '+(b%'static')+' (void)x; }'
    elif p=='fl': u='void use(void*); void h(void) { '+(b%'')+' use(&x); }'
    else:
        d,i=(b%'').strip().split(' = ',1)
        if not i.startswith('{'): continue
        k=d.rindex('x'); u=f'void usec(const void*); void h(void) {{ usec(&({d[:k]}{d[k+1:]}){i[:-1]}); }}'
    U.append(u)
W=S+'/t/ic'; os.makedirs(W,exist_ok=True)
fl=['-std=gnu17','-w','-ferror-limit=0','-fsyntax-only']
bad=set(); N=400
def clang(k):
    fn=f'{W}/c{k}.c'; L=U[k*N:(k+1)*N]
    import re
    txt=PRE+''.join((re.sub(r'\bx\b',f'x{i}',u.replace(' h(void)',f' h{i}(void)')))+'\n' for i,u in enumerate(L)); open(fn,'w').write(txt)
    e=subprocess.run(['clang',*fl,fn],capture_output=True,text=True).stderr
    return {k*N+int(m)-2 for m in re.findall(r'\.c:(\d+):\d+: error',e)}
def ours(a):
    d,i=a; fn=f'{W}/u{os.getpid()}_{i%64}_{D.index(d)}_{i}.c'; open(fn,'w').write(PRE+U[i]+'\n')
    r=subprocess.run([f'{S}/{d}','-w','-c',fn,'-o','/dev/null'] if '-O2' not in d else [f'{S}/{d.split()[0]}','-O2','-w','-c',fn,'-o','/dev/null'],capture_output=True,text=True); os.unlink(fn); return a,r.returncode,r.stderr
with cf.ThreadPoolExecutor(8) as ex:
    for s in ex.map(clang,range((len(U)+N-1)//N)): bad|=s
    print(len(U),'units, clang refuses',len(bad)); acc=[];ref=[];cr=[]
    for (d,i),rc,err in ex.map(ours,((d,i) for d in D for i in range(len(U)))):
        if rc not in (0,1): cr.append((d,i,rc))
        elif rc==0 and i in bad: acc.append((d,i))
        elif rc==1 and i not in bad: ref.append((d,i,err))
print('accepted, clang refuses:',len(acc)); [print('  ',d,U[i]) for d,i in acc[:14]]
print('refused, clang accepts:',len(ref)); [print('  ',d,U[i],'->',e.strip()[-90:]) for d,i,e in ref[:14]]
print('crashes',len(cr),cr[:3])
