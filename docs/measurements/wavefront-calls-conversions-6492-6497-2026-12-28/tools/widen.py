import subprocess,itertools,sys
S='/tmp/claude-0/s/459211951832/scratchpad/'; D=sys.argv[1]
import glob; CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
P='_Pragma("GCC diagnostic push") _Pragma("GCC diagnostic pop")'
PI='_Pragma("GCC diagnostic push") _Pragma("GCC diagnostic ignored \\"-Wincompatible-pointer-types\\"")'
PO='_Pragma("GCC diagnostic pop")'
AI='static inline __attribute__((always_inline)) int ai(int x) { return h(x) + 1; }'
HEAD='int h(int); int v(const char*, int); int w(int, const char*, int); int u(const char*, ...); int n(int, const char*); int o(int*); %s\n'%AI
inner={'none':'1','call':'h(1)','pragma':'({ %s h(1); })'%P,'inline':'ai(1)','inline2':'ai(ai(2))','pragma-ign':'({ %s h(1); %s 2; })'%(PI,PO),'full':'('+' + '.join(['h(1)']*140)+')','nested-wide':'v(L"x", ({ %s 1; }))'%P,'nested-ok':'v("x", ({ %s 1; }))'%P,'inline-in-pragma':'({ %s ai(3); })'%P}
outer={'wide-first':'v(%s"abc", {i})','wide-second':'w({i}, %s"abc", {i})','wide-between':'w({i}, %s"abc", 1)','variadic':'u(%s"abc", {i})','wide-last':'n({i}, %s"abc")','deep':'v("a", v(%s"abc", {i}))','deep2':'v(%s"abc", v("a", {i}))','two':'v("a", {i}) + v(%s"abc", 1)','int-arg':'w(h({i}), %s"abc", h({i}))','sib':'v(%s"q", 1) + v("b", {i})'}
bad=n=0
for (ik,i),(ok,o),pre in itertools.product(inner.items(),outer.items(),('','L','u','U','u8')):
    e=(o%pre).replace('{i}',i)
    c=HEAD+'int t(int* p) { return %s; }\n'%e
    f=S+'t/wd.c'; open(f,'w').write(c); n+=1
    a=subprocess.run([CL,'-w','-fsyntax-only',f],capture_output=True,text=True).returncode!=0
    for d in ('buster-cc','buster-opt'):
        r=subprocess.run([D+'/'+d,'-w','-c',f,'-o',S+'t/wd.o'],capture_output=True,text=True)
        if (r.returncode!=0)!=a: bad+=1; print(d,ik,ok,repr(pre),'clang',a,'ours',r.returncode,r.stderr[:80]) if bad<25 else 0
# a wrong argument in the outer call, read before the settlement
for (ik,i) in inner.items():
    for o,l in (('w(1, p, {i})','pointer'),('o(q)+o(p)+o({i} ? q : q)','tern'),('w({i}, p, {i})','p2'),('w(1, "a", {i})','fine'),('v(p, {i})','p3')):
        c=HEAD+'int t(int* p, char* q) { return %s; }\n'%o.replace('{i}',i); f=S+'t/wd.c'; open(f,'w').write(c); n+=1
        a=subprocess.run([CL,'-w','-fsyntax-only',f],capture_output=True,text=True).returncode!=0
        for d in ('buster-cc','buster-opt'):
            r=subprocess.run([D+'/'+d,'-w','-c',f,'-o',S+'t/wd.o'],capture_output=True,text=True)
            if (r.returncode!=0)!=a: bad+=1; print(d,ik,l,'clang',a,'ours',r.returncode,r.stderr[:80])
print(n,'units',bad,'differ')
