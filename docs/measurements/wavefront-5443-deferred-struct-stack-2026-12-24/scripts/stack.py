import subprocess,resource,sys
from concurrent.futures import ThreadPoolExecutor as T
cc=sys.argv[1];C={}
def chain(n,f,first='struct S0{char x[4];};'):
    return '\n'.join([first]+[f(i) for i in range(1,n)])
def fin(n): return f'\nint main(void){{return sizeof(struct S{n-1})==0;}}'
for n in (1000,2000,4000,7900):
    C[f'dim{n}']=chain(n,lambda i:f'struct S{i}{{char a[sizeof(struct S{i-1})];}};')+fin(n)
    C[f'member{n}']=chain(n,lambda i:f'struct S{i}{{struct S{i-1} a;}};')+fin(n)
    C[f'offsetof{n}']=chain(n,lambda i:f'struct S{i}{{char a[__builtin_offsetof(struct S{i-1},b)+1];char b;}};','struct S0{char a[1];char b;};')+fin(n)
    C[f'typeofm{n}']=chain(n,lambda i:f'struct S{i}{{__typeof__(((struct S{i-1}*)0)->a) a;}};','struct S0{int a;};')+fin(n)
    C[f'alignas{n}']=chain(n,lambda i:f'struct S{i}{{_Alignas(struct S{i-1}) char a;}};')+fin(n)
    C[f'alignof{n}']=chain(n,lambda i:f'struct S{i}{{char a __attribute__((aligned(_Alignof(struct S{i-1}))));}};')+fin(n)
    C[f'bitf{n}']=chain(n,lambda i:f'struct S{i}{{int a:sizeof(struct S{i-1})?3:4;}};')+fin(n)
    C[f'enum{n}']=chain(n,lambda i:f'struct S{i}{{enum{{E{i}=sizeof(struct S{i-1})}}e;}};')+fin(n)
    C[f'generic{n}']=chain(n,lambda i:f'struct S{i}{{char a[_Generic((struct S{i-1}*)0,struct S{i-1}*:sizeof(struct S{i-1}),default:1)];}};')+fin(n)
d=250
C['p_stmtexpr']='int main(void){return '+'({'*120+'0;'+'});'*119+'});}'
C['p_stmtexpr_call']='int f(int a){return a;}int main(void){return '+'f(({'*80+'0;'+'}));'*79+'}));}'
C['p_call']='int f(int a){return a;}int main(void){return '+'f('*d+'0'+')'*d+';}'
C['p_call9']='int f(int a,int b,int c,int d,int e,int g,int h,int i,int j){return a;}int main(void){return '+'f(1,2,3,4,5,6,7,8,'*d+'0'+')'*d+'*0;}'
C['p_callv']='int f(int a,...){return a;}int main(void){return '+'f(0,'*d+'0'+')'*d+';}'
C['p_calld']='double f(double a){return a;}int main(void){return '+'f('*d+'0'+')'*d+';}'
C['p_ai']='static inline __attribute__((always_inline)) int f(int a){return a;}int main(void){return '+'f('*d+'0'+')'*d+';}'
C['p_lit']='struct S{int a;};int main(void){return '+'(struct S){'*d+'0'+'}.a'*d+';}'
C['p_index']='int a[4];int main(void){return '+'a['*d+'0'+']'*d+';}'
C['p_typeof']='int main(void){'+'__typeof__('*d+'0'+')'*d+' x=0;return x;}'
C['p_sizeofs']='int main(void){return 0*'+'sizeof(struct{char x['*100+'1'+'];})'*100+';}'
C['p_gen']='int main(void){return '+'_Generic(1,int:'*d+'0'+')'*d+';}'
C['p_choose']='int main(void){return '+'__builtin_choose_expr(1,'*d+'0'+',0)'*d+';}'
C['p_expect']='int main(int c,char**v){return '+'__builtin_expect('*d+'c'+',1)'*d+'==99;}'
C['p_atomic']='int x;int main(void){return '+'__atomic_add_fetch(&x,'*d+'0'+',5)'*d+';}'
C['p_tern']='int main(int c,char**v){return '+'(c==9?1:'*d+'0'+')'*d+';}'
C['p_and']='int main(int c,char**v){if('+'(c&&'*d+'0'+')'*d+')return 1;return 0;}'
C['p_fnptr']='int (*(*x)(void))(void);int main(void){return 0;}int g('+'int(*)('*d+'int'+')'*d+');'
C['p_asm']='int main(void){int x=0;'+'({__asm__("":"+r"(x));x+='*120+'0;'+'});'*120+'return x;}'
C['p_gfloat']='double g='+'('*d+'0'+')'*d+';int main(void){return g;}'
C['p_gcast']='double g='+'(double)('*d+'0'+')'*d+';int main(void){return g;}'
C['p_glit']='struct L{struct L*n;};struct L*g='+'&(struct L){'*d+'0'+'}'*d+';int main(void){return !g;}'
C['p_ctl_stmt']='int main(int c,char**v){int r=0;'+'if(c==9){'*100+'r='+'({'*100+'0;'+'});'*100+'}'*100+'return r;}'
C['p_offs']='struct S{int a[4];};int main(void){return '+'__builtin_offsetof(struct S,a['*d+'0'+'])'*d+';}'
C['p_vec']='typedef int V __attribute__((vector_size(16)));V f(V a){return a;}int main(void){V v={0};return '+'f('*d+'v'+')'*d+'[0];}'
C['p_sret']='struct B{long a[9];};struct B f(struct B a){return a;}int main(void){struct B v={0};return '+'f('*d+'v'+')'*d+'.a[0];}'
def run(k,mb):
    def pre():
        resource.setrlimit(resource.RLIMIT_STACK,(mb<<10,mb<<10)); resource.setrlimit(resource.RLIMIT_CORE,(0,0))
    return subprocess.run([cc,'-c',k+'.c','-o',f'{k}.o'],preexec_fn=pre,capture_output=True,timeout=60)
def one(k):
    open(k+'.c','w').write(C[k])
    r=run(k,2<<20)  # 2 GB
    msg=r.stderr.decode(errors='replace').strip()[-90:]
    lo,hi=64,2<<20
    while hi-lo>max(32,hi//50):
        m=(lo+hi)//2
        if run(k,m).returncode==r.returncode: hi=m
        else: lo=m
    x=''
    if r.returncode==0:
        q=subprocess.run(['clang',k+'.o','-o',k+'.x'],capture_output=True)
        x=subprocess.run(['./'+k+'.x']).returncode if q.returncode==0 else 'link'
    return f'{k:16} rc={r.returncode} run={x} stack={hi} KB {msg}'
with T(4) as t:
    for l in t.map(one,[k for k in C if len(sys.argv)<3 or k.startswith(sys.argv[2])]): print(l,flush=True)
