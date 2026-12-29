import subprocess,itertools
S='/tmp/claude-0/s/522447202071/scratchpad/'
P='struct S{int a;}; typedef int T; typedef int A[3]; extern int o; int n; int g(void);\n'
pl=['int f(void){return sizeof(%s);}','int f(void){return _Alignof(%s);}','int f(void){return _Generic(o,%s:1,default:2);}','int f(int a){return (int)(%s)a;}','int f(int a){return (%s){1};}','int f(void){return __builtin_offsetof(%s,a);}','int f(void){return __builtin_types_compatible_p(%s,int);}','int f(int k,...){__builtin_va_list v;__builtin_va_start(v,k);return (int)__builtin_va_arg(v,%s);}','int f(void){__typeof__(%s) x; return sizeof x;}','_Atomic(%s) x;','_Alignas(%s) int x;','int a[sizeof(%s)];','_Static_assert(sizeof(%s)>0,"");']
base=['int','_Complex','_Complex double','unsigned','T','const','const int','struct S','__typeof__(o)','_Atomic int','__extension__ int','long','signed','float _Complex']
tail=['',' foo',' 3',' o',' *',' *foo',' * *',' T','[2]',' foo[2]',' (*)(void)',' (*foo)(void)','[2][3]',' int',' + 1',' )(',' const',',']
cnt={};n=0
for q in pl:
  for b in base:
    for t in tail:
      src=P+q%(b+t)+'\n'; n+=1
      open(S+'lt.c','w').write(src)
      r=[subprocess.run(c.split()+['-c',S+'lt.c','-o','/dev/null'],capture_output=True).returncode for c in ['clang -w -std=gnu17',S+'mn/buster-cc',S+'mg/buster-cc',S+'mn/buster-opt',S+'mg/buster-opt']]
      r=[int(x!=0) for x in r]
      k=(q,tuple(r))
      if r[2]!=r[0] or r[4]!=r[0]: cnt.setdefault(k,[]).append(b+t)
      if any(r[i]==r[0] and r[i+1]!=r[0] for i in (1,3)): print('WORSE',r,q%(b+t))
print(n)
for k,v in cnt.items(): print(k,len(v),v[:7])
