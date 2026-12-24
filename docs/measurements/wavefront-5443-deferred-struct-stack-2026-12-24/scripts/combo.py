import sys
src=open(sys.argv[2]).read().split("d=250")[0]; tail="def run(k,mb):"+open(sys.argv[2]).read().split("def run(k,mb):")[1]
exec(src);C.clear()
def par(i,k,inner): return 'sizeof(struct{char x['*k+inner+'];})'*k
for n,k in ((8,60),(8,100),(30,60),(60,60)):
    C[f'mix{n}x{k}']=chain(n,lambda i:f'struct S{i}{{char a[{par(i,k,f"sizeof(struct S{i-1})")}];}};')+fin(n)
for n,k in ((30,200),(100,200)):
    C[f'plain{n}x{k}']=chain(n,lambda i:f'struct S{i}{{char a[{"("*k}sizeof(struct S{i-1}){")"*k}];}};')+fin(n)
A='static inline __attribute__((always_inline)) int '
for n,k in ((10,0),(100,0),(8,60),(30,60),(200,10)):
    C[f'ai{n}x{k}']=A+'f0(int a){return a;}\n'+'\n'.join(A+f'f{i}(int a){{return '+'({'*k+f'f{i-1}(a);'+'});'*max(k-1,0)+('})' if k else '')+(';' if k else '')+'}' for i in range(1,n))+f'\nint main(void){{return f{n-1}(0);}}'
for n,k in ((8,60),(30,60)):
    C[f'aip{n}x{k}']='int g(int a){return a;}'+A+'f0(int a){return a;}\n'+'\n'.join(A+f'f{i}(int a){{return '+'g('*k+f'f{i-1}(a)'+')'*k+';}' for i in range(1,n))+f'\nint main(void){{return f{n-1}(0);}}'
exec(tail.replace("startswith(sys.argv[2])","startswith('')"))
