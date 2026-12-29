import subprocess,sys
S='/tmp/claude-0/s/522447202071/scratchpad/'
P=''.join('struct R%d { int a; };\n'%i for i in range(70))+'''typedef int I; typedef const int CI; typedef volatile int VI; typedef _Atomic int AI; typedef _Atomic(int) AI2; typedef _Atomic int *PAI; typedef _Atomic(int *) AP; typedef int *_Atomic AP2; typedef int *const CP; typedef const int *PC;
struct S { int n; char c; }; struct B { char c[40]; }; union U { int i; float f; }; typedef struct S St; typedef const struct S CSt; typedef _Atomic struct S ASt; typedef _Atomic(struct S) ASt2; typedef struct S *PS; typedef _Atomic(struct S) *PAS; typedef _Atomic(PS) APS;
typedef int (*F)(void); typedef _Atomic(F) AF; typedef F *PF; typedef AF *PAF; typedef int A3[3]; typedef AI AA[3]; typedef AI (*PAA)[3]; typedef int Fn(void); enum E { X }; typedef _Atomic enum E AE; typedef _Atomic double AD; typedef _Atomic(long double) ALD; typedef _Atomic __int128 AI128; typedef __int128 I128; typedef _Atomic(union U) AU; typedef _Atomic(struct B) AB; typedef _Atomic _Bool ABo; typedef _Atomic(_Complex double) ACD; typedef CI CA[2]; typedef float V4 __attribute__((vector_size(16)));
'''
T='I CI VI AI AI2 PAI AP AP2 CP PC St CSt ASt ASt2 PS PAS APS F AF PF PAF A3 AA PAA Fn AE AD ALD AI128 I128 AU AB ABo ACD CA V4'.split()+['struct R%d'%i for i in range(70)]+['struct R%d *'%i for i in range(0,70,5)]+['AI **','AP *','AF **','ASt2 *','struct B','union U','enum E','long double','_Complex double','_Bool','int *restrict','const AI *','AI *const','AI *volatile','struct S *_Atomic','AI (*)(AI)','AI (*(*)(void))[2]','double','short','char *','AD *','AI128 *','ALD *','AB *','AU *','AE *']
B=sys.argv[1:];bad=0;n=0
for f in ['%s a;','%s *a;','int f(void){ %s a; return sizeof a; }','int a=sizeof(%s);','void f(%s p){(void)p;}','struct Q{%s m;} q;']:
  for t in T:
    open(S+'at.c','w').write(P+f.replace('%s','_Atomic(%s)'%t)+'\n');n+=1
    r=[]
    for c in ['clang -w -std=gnu17']+[S+b for b in B]:
      x=subprocess.run(c.split()+['-c',S+'at.c','-o','/dev/null'],capture_output=True,text=True);r.append(x.returncode)
    if any(q!=r[0] for q in r): bad+=1;print(r,f.replace('%s',t),x.stderr.split('error: ')[-1][:80].strip())
print(n,bad)
