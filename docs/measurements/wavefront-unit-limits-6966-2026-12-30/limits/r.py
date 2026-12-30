import subprocess as sp,os,sys
from concurrent.futures import ThreadPoolExecutor
P='''struct S{struct S*n;int v;struct S*a[1];struct{struct S*m;}d;int b:5;};struct B{char c[40];};struct B9{char c[9];};struct Z{int q[3];};
void cl(int*p);void clz(struct Z*p);extern struct B gb;extern struct B9 g9;extern double gd;extern long double gl;int cc(int a,...);extern volatile int vv;
'''
fills=list(range(0,60,20))+[int(x) for x in range(1100,2760,23)]
def fn(i,k,args,body,pre=''): return f'int f{i}({args}){{{pre}'+'a=a*3+b;'*k+f'{body}}}\n'
R={}
def rt(n,args,body,pre=''): R[n]=P+''.join(fn(i,k,args,body,pre) for i,k in enumerate(fills))
A='int a,int b,struct S*s'
rt('comma-decl',A,'int '+','.join(f'v{i}=a' for i in range(900))+';return v3;')
rt('comma-decl-expr',A,'int '+','.join(f'v{i}=a*b+{i}' for i in range(500))+';return v3;')
rt('comma-zero',A,'struct Z '+','.join(f'v{i}={{0}}' for i in range(400))+';return v3.q[1];')
rt('comma-struct',A,'struct B '+','.join(f'v{i}=gb' for i in range(100))+';return v3.c[1];')
rt('comma-vla',A,'int '+','.join(f'v{i}[a]' for i in range(100))+';return v3[1];')
rt('comma-cleanup',A,'int '+','.join(f'v{i} __attribute__((cleanup(cl)))=a' for i in range(300))+';return a;')
rt('cleanup',A,'return a;','int '+','.join(f'v{i} __attribute__((cleanup(cl)))' for i in range(500))+';')
rt('cleanup-vla',A,'return a;',''.join(f'int w{i}[a];int v{i} __attribute__((cleanup(cl)));' for i in range(120)))
for n,op in(('neg','-~'),('not','!!'),('cast','(char)(short)'),('casti','(long)(float)'),('castd','(double)(int)')): rt('unary-'+n,A,'return '+op*28+'a;')
rt('and',A,'return '+'&&'.join(['a']*1500)+';'); rt('and-mem',A,'return '+'&&'.join(['s->n->v']*900)+';')
rt('tern',A,'return '+'a?b:'*28+'a;'); rt('tern-r',A,'return '+'a?'*28+'b'+':a'*28+';')
rt('assign',A,';'.join([''])+'a='+'b=a='*14+'3;return a;') ; rt('assign-st',A,'struct B x,y;'+'x='+'y=x='*14+'gb;return x.c[0];')
rt('comma-op',A,'a++'+',b++,a+=b,s->v++,s->b=a,vv++'*300+';return a;'); rt('comma-st',A,'struct B x;x=gb'+',x=gb'*300+';return a;'); rt('comma-9',A,'struct B9 x;x=g9'+',x=g9'*300+';return a;')
rt('args-int',A,'return cc('+','.join(['a']*120)+');'); rt('args-st',A,'return cc(a,'+','.join(['gb']*110)+');'); rt('args-9',A,'return cc(a,'+','.join(['g9']*110)+');'); rt('args-d',A,'return cc(a,'+','.join(['gd']*110)+');'); rt('args-ld',A,'return cc(a,'+','.join(['gl']*110)+');')
rt('nest-call',A,'return '+'cc('*100+'a'+')'*100+';')
rt('paren-arrow',A,'return '+'('*100+'s'+('->n'*63+')')*100+'->v;')
rt('sub',A,'return s'+'->a[0]'*2000+'->v;'); rt('suba',A,'return s'+'[a].n'*1500+'->v;'); rt('arrow',A,'return s'+'->n'*3000+'->v;')
rt('binop-mem',A,'return s->v'+'+s->n->v*s->b-(a^b)'*700+';'); rt('binop-d',A,'return gd'+'+gd*a'*700+';'); rt('binop-ld',A,'return gl'+'+gl*a'*500+';')
rt('stmtexpr',A,'return '+'+'.join(['({int q=a;q+b;})']*500)+';'); rt('spill',A,'return '+'a*b+('*28+'a'+')'*28+';'); rt('spillm',A,'return '+'s->v*('*28+'a'+')'*28+';')
rt('init-list',A,'int q[600]={'+','.join(['a']*600)+'};return q[1];'); rt('init-st',A,'struct B q[80]={'+','.join(['gb']*80)+'};return q[1].c[0];')
for n,t in(('int','int'),('d','double'),('st','struct B'),('9','struct B9'),('ld','long double'),('al','__attribute__((aligned(64))) int'),('als','__attribute__((aligned(64))) struct B'),('c','char')):
    R['param-'+n]=P+''.join(f'int f{i}({",".join(f"{t} p{j}" for j in range(126))}){{int a=1;return a;}}\n' for i in range(120))
    R['param-use-'+n]=P+''.join(f'int f{i}({",".join(f"{t} p{j}" for j in range(126))}){{int a=1,b=2;{"a=a*3+b;"*(i*9)}return *(char*)&p3+a;}}\n' for i in range(100))
for n,op in(('neg','-~'),('cast','(char)(short)'),('casti','(long)(float)')): rt('many-'+n,A,'return '+'+'.join([op*25+'a']*30)+';')
rt('many-tern',A,'return '+'+'.join(['('+'a?b:'*25+'a)']*30)+';')
rt('sub-args',A,'return s'+'[cc(a,b)].n'*600+'->v;'); rt('sub-expr',A,'return s'+'->a[a*b-(a^b)]'*700+'->v;'); rt('inc-chain',A,'return s'+'->n++->n'*900+'->v;'); rt('dot-arrow',A,'return s'+'->d.m'*2500+'->v;'); rt('call-chain',A,'return s'+'->fp(s)'*600+'->v;')
R['call-chain']=R['call-chain'].replace('int b:5;}','int b:5;struct S*(*fp)(struct S*);}')
rt('paren-sub',A,'return '+'('*25+'s'+('[a].n'*200+')')*25+'->v;'); rt('paren-dot',A,'return '+'('*25+'s'+('->d.m'*200+')')*25+'->v;'); rt('paren-cast',A,'return '+'((struct S*)'*20+'s'+('->n'*200+')')*20+'->v;')
rt('cleanup-loop',A,'for(int i=0;i<a;i++){int '+','.join(f'v{i} __attribute__((cleanup(cl)))' for i in range(450))+';if(b)continue;if(a>9)break;if(vv)goto out;if(b>3)return a;}out:return b;')
rt('cleanup-st',A,'return a;','struct Z '+','.join(f'v{i} __attribute__((cleanup(clz)))' for i in range(450))+';')
rt('cleanup-ret-st',A,'return s->n->v+({struct Z z __attribute__((cleanup(clz)));a;});',''.join(f'struct Z v{i} __attribute__((cleanup(clz)));' for i in range(200)))
os.makedirs('u',exist_ok=True)
for n,s in R.items(): open(f'u/{n}.c','w').write(s)
def run(a):
    n,g=a; o=f'u/{n}.{g}.g'
    if os.path.exists(o): os.remove(o)
    r=sp.run(['./cc','-w','-c',f'u/{n}.c','-o',f'u/{n}.{g}.o'],env={**os.environ,'GM':str(g),'GO':o},capture_output=True,text=True)
    return n,g,(int(open(o).read()) if os.path.exists(o) else 0),r.returncode,r.stderr[:80]
FULL=(1<<22)-1
if __name__=='__main__':
    M=[int(x,0) for x in sys.argv[1:]]
    with ThreadPoolExecutor(3) as ex: a={(n,g):(m,rc,e) for n,g,m,rc,e in ex.map(run,[(n,g) for n in R for g in M])}
    for n in R:
        v=[a[n,g][0] for g in M]
        if max(v)>7960 or a[n,M[0]][1]: print(f'{n:16}',v,a[n,M[0]][1:] if a[n,M[0]][1] else '')
    print('routes',len(R),'over 8208:',[sum(a[n,g][0]>8208 for n in R) for g in M])
