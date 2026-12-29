import subprocess,sys
S='/tmp/claude-0/s/522447202071/scratchpad/'
T=['__typeof__(int (*)[k])','__typeof__(int[k])','_Atomic(int (*)[k])','_Atomic(int[k])','const __typeof__(int (*)[k])','_Atomic(__typeof__(int (*)[k]))','__typeof__(int (*)[3])','__typeof__(pk)','_Atomic(int *)','__typeof__(int (*(*)(void))[k])']
F=['%s a;','%s *a;','extern %s a;','static %s a;','typedef %s A;','%s f(void);','void f(%s p);','void f(%s);','void f(%s p){(void)p;}','struct S{%s m;} s;','union S{%s *m;} s;','int a=sizeof(%s);','int a=_Alignof(%s);','int a=_Generic((%s)0,int:1,default:2);','int a=sizeof(%s *);','_Static_assert(sizeof(%s)>0,"");','_Alignas(%s) int a;','int a[sizeof(%s)];','void *a=(%s)0;','enum{E=sizeof(%s)};','int f(){return sizeof(%s);}','void f(){%s a; (void)a;}','void f(){typedef %s A;}','void f(){extern %s a;}','void f(){static %s a;}','void f(){struct S{%s m;};}','int f(p) %s p;{return !p;}','int f(){return _Generic((%s)0,int:1,default:2);}','int a=__builtin_types_compatible_p(%s,int);','%s f(void){return 0;}','struct S{int x; } a[sizeof(%s)>0?1:2];','long a=sizeof(struct{%s m;});','void f(void (*g)(%s q)){}','void (*g)(%s q);','int f(){return sizeof(__typeof__(%s));}','int a=sizeof(__typeof__(%s));']
bad=0;n=0
B=sys.argv[1:]
for f in F:
  for t in T:
    src='int k=3; int (*pk);\n'+f.replace('%s',t)+'\n'; open(S+'vm.c','w').write(src); n+=1
    r=[]
    for c in ['clang -w -std=gnu17']+[S+b for b in B]:
      x=subprocess.run(c.split()+['-c',S+'vm.c','-o','/dev/null'],capture_output=True,text=True); r.append(int(x.returncode!=0) if x.returncode in(0,1) else x.returncode)
      if len(r)==len(B)+1: e=x.stderr.split('error: ')[-1].strip()[:70]
    if any(q!=r[0] for q in r[1:]): bad+=1; print(r,f.replace('%s',t),'|',e)
print(n,bad)
