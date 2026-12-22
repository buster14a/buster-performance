# steprun.py BIN FUNC LINE_FILE DECL: instructions a declaration costs in FUNC by source line of LINE_FILE: nine copies minus three, single-stepped.
import subprocess,re,sys,collections,os
binf,fn,lf,t=sys.argv[1:5]; D='/tmp/claude-0/s/544133633855/scratchpad/sr%d/'%os.getpid(); os.makedirs(D,exist_ok=True); mn=float(sys.argv[5]) if len(sys.argv)>5 else 1
PRE='#define hidden __attribute__((__visibility__("hidden")))\n#define TH __attribute__ ((__nothrow__))\n#define IN static __inline__ __m __attribute__((__always_inline__, __nodebug__, __target__("avx512f"), __min_vector_width__(512)))\ntypedef long __m;\n'
ONE=int(os.environ.get('ONE','0'))  # ONE=k: the k-th call alone, for a function called once a declaration
def run(n):
    open(D+'st.c','w').write(PRE+''.join(t.replace('@',str(i))+'\n' for i in range(n))+'int z(void) { return 0; }\n')
    open(D+'st.gdb','w').write('set pagination off\nbreak *%s\n%srun -O0 -c %sst.c -o %sst.o\nset $ra=*(long*)$rsp\nwhile $pc != $ra\nprintf "PC %%lx\\n", $pc\nstepi\nend\nkill\nquit\n'%(fn,'ignore 1 %d\n'%(ONE-1) if ONE>1 else '',D,D))
    o=subprocess.run(['timeout','200','gdb','-batch','-x',D+'st.gdb',binf],capture_output=True,text=True).stdout
    return collections.Counter(int(x,16) for x in re.findall(r'^PC (\w+)',o,re.M))

if ONE: d=dict(run(ONE+2))
else: a,b=run(3),run(9); d={k:(b[k]-a[k])/6 for k in b if b[k]!=a[k]}
u=sorted(d)
f=subprocess.run(['/usr/lib/llvm-23/bin/llvm-symbolizer','--obj='+binf],input='\n'.join(hex(x) for x in u)+'\n',capture_output=True,text=True).stdout.strip('\n').split('\n\n')
S=open('/home/user/buster/src/buster/compiler/'+lf).read().split('\n'); B=collections.defaultdict(float); W=collections.defaultdict(collections.Counter); A=collections.defaultdict(list)
for x,q in zip(u,f):
    l=q.split('\n'); k=(l[0],0)
    for i in range(0,len(l)-1,2):
        m=re.search(re.escape(lf)+r':(\d+)',l[i+1])
        if m: k=(l[i],int(m.group(1))); break
    B[k]+=d[x]; W[k][l[0]]+=d[x]; A[k].append(x)
print('%.1f instructions'%sum(d.values()))
dis={}
if os.environ.get('ASM'):
    for l in subprocess.run(['objdump','-d','--no-show-raw-insn','--disassemble='+fn,binf],capture_output=True,text=True).stdout.split('\n'):
        p=l.split('\t')
        if len(p)>1: dis[int(p[0].strip(' :'),16)]=' '.join(p[1].split())
for k,n in sorted(B.items(),key=lambda z:(z[0][1],z[0][0])):
    if n>=mn: print('%6.1f %5d %-22s %s'%(n,k[1],W[k].most_common(1)[0][0][:22],S[k[1]-1].strip()[:110] if k[1] else k[0]))
    if n>=mn and dis: print('            '+' | '.join(dis.get(x,'?') for x in A[k])[:700])
