import subprocess
S='/tmp/claude-0/s/522447202071/scratchpad/'
D=['struct T{int a;};','union T{int a;};','enum T{A};','struct T;','union T;','']
U=['struct T x;','union T x;','enum T x;','const struct T x;','struct T const x;','struct T *p;','union T const *p;','enum T const *p;','struct __attribute__((packed)) T *p;','enum __attribute__((unused)) T x;','__typeof__(struct T *) p;','_Atomic(struct T *) p;','_Atomic(union T) *p;','typedef enum T E;','struct T;','union T;','enum T;','struct T{int b;};','union T{int b;};','enum T{B};','extern struct T f(void);','static union T *g;']
P=['%d %u','int f(void){%d {%u} return 1;}','%d int f(void){%u return 1;}','int f(void){%d %u return 1;}','%d int f(void){return sizeof(int*);} %u','int f(int n,int (*a)[n+sizeof(%e)],%q){return 1;}']
n=bad=0
def run(src):
    global n,bad
    open(S+'tg.c','w').write(src+'\n');r=[];n+=1
    for c in ['clang -w -std=gnu17',S+'mn/buster-cc',S+'mn/buster-opt',S+'mg/buster-cc',S+'mg/buster-opt']:
        r.append(subprocess.run(c.split()+['-c',S+'tg.c','-o','/dev/null'],capture_output=True).returncode)
    if r[3]!=r[0] or r[4]!=r[0]:
        bad+=1; print('WORSE' if r[1]==r[0] and r[3]!=r[0] or r[2]==r[0] and r[4]!=r[0] else 'same ',r,src[:150])
for q in P[:5]:
  for d in D:
    for u in U: run(q.replace('%d',d).replace('%u',u))
for e in ['struct T{int x;}','union T{int x;}','enum T{K}','__typeof__(struct T{int x;})','_Atomic(struct T{int x;} *)','const struct T{int x;}','struct T{int x;} (*const)(void)','int (*const)(struct T{int x;})','struct T{struct V{int y;} v;}','(struct T{int x;}){1}.x+0']:
  for u in ['struct T *b','union T *b','enum T *b','char (*b)[sizeof(struct T)]','struct T b','int b[sizeof(struct V)]']:
    x='sizeof('+e+')'
    run('int g(void); int f(int (*a)[g()+%s], %s){return 1;}'%(x,u)); run('int f(int n,int (*a)[n+%s], %s){return 1;}'%(x,u)); run('int f(int n){int a[n+%s]; { %s; } return 1;}'%(x,u))
print(n,bad)
