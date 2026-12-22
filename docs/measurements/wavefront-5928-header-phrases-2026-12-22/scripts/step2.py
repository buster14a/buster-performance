# instructions a declaration costs in wf_fs_phrase_run: a run of N copies minus a run of 2 copies
import subprocess,re
D='/tmp/claude-0/s/544133633855/scratchpad/'
def run(t,n):
    open(D+'st.c','w').write('#define hidden __attribute__((__visibility__("hidden")))\n#define TH __attribute__ ((__nothrow__))\n#define IN static __inline__ __m __attribute__((__always_inline__, __nodebug__, __target__("avx512f"), __min_vector_width__(512)))\ntypedef long __m;\n'+''.join(t.replace('@',str(i))+'\n' for i in range(n))+'int z(void) { return 0; }\n')
    open(D+'st.gdb','w').write('set pagination off\nbreak *wf_fs_phrase_run\nrun -O0 -c %sst.c -o %sst.o\nset $n=0\nset $ra=*(long*)$rsp\nwhile $pc != $ra\nstepi\nset $n=$n+1\nend\nprintf "N %%d\\n", $n\nkill\nquit\n'%(D,D))
    o=subprocess.run(['timeout','100','gdb','-batch','-x',D+'st.gdb','/home/user/buster/build/ceiling/out/wf3_cc'],capture_output=True,text=True).stdout
    m=re.search(r'N (\d+)',o); return int(m.group(1)) if m else -1
for t in ['extern int f@ (int a, char *b);','int f@(int);','extern int f@ (int a, char *b) TH;','extern int f@(void);','extern const char *f@ (const char *a, unsigned long n);','hidden int f@(int);','extern int (f@) (int a, char *b);','extern __m f@ (int);','typedef unsigned long int T@;','typedef __m T@;','extern unsigned long f@ (const void *__restrict, unsigned long, unsigned long, void *__restrict);','IN f@(__m a) { return a; }']:
    a,b=run(t,3),run(t,9); print('%6.1f instructions a declaration (3: %d, 9: %d)  %s'%((b-a)/6,a,b,t))
