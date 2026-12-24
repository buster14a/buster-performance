import sys
src=open(sys.argv[2]).read().split("d=250")[0]; tail="def run(k,mb):"+open(sys.argv[2]).read().split("def run(k,mb):")[1]
exec(src);C.clear()
L='struct Z{int a[4];char b;};struct S{int x[sizeof(struct Z)];};'
# one body at the caps, parsed lazily
W={
 'nestsz':lambda k:'sizeof(struct{char x['*k+'1'+'];})'*k,
 'nesttag':lambda k:''.join(f'sizeof(struct Q{i}{{char x[' for i in range(k))+'1'+'];})'*k,
 'unionsz':lambda k:'sizeof(union{char x['*k+'1'+'];})'*k,
 'typeof':lambda k:'sizeof(__typeof__('*(k//2)+'0'+'))'*(k//2),
 'typeofst':lambda k:'sizeof(__typeof__(struct{char x['*(k//2)+'1'+'];}))'*(k//2),
 'offs':lambda k:'__builtin_offsetof(struct Z,a['*k+'0'+'])/9'*k+'+1',
 'cast':lambda k:'(int)('*k+'1'+')'*k,
 'gen':lambda k:'_Generic(1,int:'*k+'1'+')'*k,
 'genst':lambda k:'_Generic(1,int:sizeof(struct{char x['*(k//2)+'1'+'];}))'*(k//2),
 'gensel':lambda k:'_Generic('*k+'1'+',int:1)'*k,
 'enumb':lambda k:''.join(f'sizeof(enum{{E{i}=' for i in range(k))+'1'+'})'*k,
 'align':lambda k:'sizeof(struct{_Alignas('*(k//2)+'8'+') char c;})'*(k//2),
 'attr':lambda k:'sizeof(struct{char c __attribute__((aligned('*(k//4)+'8'+')));})'*(k//4),
 'fnp':lambda k:'sizeof(struct{int(*f)(int(*)['*(k//3)+'1'+']);})'*(k//3),
 'bitf':lambda k:'sizeof(struct{int c:'*k+'8'+';})'*k,
 'sizeofm':lambda k:'sizeof(((struct{char x['*(k//2)+'1'+'];}*)0)->x)'*(k//2),
 'complit':lambda k:'sizeof((char['*(k//1)+'1'+']){0})'*k,
 'abst':lambda k:'sizeof(int(*(*)(void))['*(k//2)+'1'+'])'*(k//2),
}
for k,f in W.items():
    C['body_'+k]=f'{L}struct B{{char m[{f(250)}];}};int main(void){{return sizeof(struct B)==0;}}'
    C['expr_'+k]=f'{L}int main(void){{return 0*({f(249)});}}'
z='sizeof(struct Z)*0'
E={
 'stmt':('({',';})',250),'stmtcall':('f(({',';}))',125),'call':('f(',')',250),'call9':('g(1,2,3,4,5,6,7,8,',')',250),
 'stmtif':('({int q=0;if(1){q=',';}q;})',120),'stmtdecl':('({int q=',';q;})',250),'stmtlit':('({int*q=(int[]){','};q[0];})',120),
 'lit':('(struct Y){','}.a',250),'stmtlitst':('(struct Y){({','; })}.a',120),'index':('a[',']',250),'atomic':('__atomic_add_fetch(&a[0],',',5)*0',250),
 'stmtret':('({for(int i=0;i<(',');i++);0;})',120),'stmtsw':('({switch(','){default:;}0;})',120),'vac':('h(0,',')',250),'stmtwh':('({while(',');0;})',120),
 'sztypeof':('sizeof(__typeof__(','))',120),'stmtcallst':('f(s(({struct Y y={','};y;})).a)',80),'memcpyish':('__builtin_expect(',',1)',250),
 'stmtasm':('({int q=',';__asm__("":"+r"(q));q;})',120),'stmttern':('({1?',':2;})',120),
}
H=L+'struct Y{int a;};struct Y s(struct Y y){return y;}int a[4];int f(int x){return x;}int g(int b,int c,int d,int e,int h,int i,int j,int k,int l){return l;}int h(int x,...){return x;}'
for k,(p,q,n) in E.items():
    C['out_'+k]=f'{H}int main(void){{int v={p*n}{z}{q*n};(void)v;return 0;}}'
exec(tail.replace("startswith(sys.argv[2])","startswith('')"))
