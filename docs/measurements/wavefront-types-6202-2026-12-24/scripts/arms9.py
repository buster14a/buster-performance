# arms.py OUT DIR REPS: counters of every binary ARM-pPAD in DIR on four corpora
import subprocess,sys,os,collections,random,glob
T=glob.glob(os.path.expanduser('~/buster-fast-bench/claude-6202-t1-sweep-*'))[0]
I=T+'/wavefront-inputs/'; C=I+'corpus/sqlite/'; L=I+'lua/src/'; K=I+'corpus/'; D='/dev/shm/ctr6202/'
lua=sorted(L+f for f in os.listdir(L) if f.endswith('.c') and f!='luac.c')
seen={}
for f in sorted(glob.glob(K+'libc/musl/src/*/x86_64/*.c'))+sorted(glob.glob(K+'libc/musl/src/*/*.c')): seen.setdefault(os.path.basename(f),f)
U={'musl':['-std=c99','-nostdinc','-ffreestanding','-D_XOPEN_SOURCE=700']+['-I'+K+x for x in ('libc/musl/arch/x86_64','libc/musl/arch/generic','musl-generated/obj/src/internal','libc/musl/src/include','libc/musl/src/internal','musl-generated/obj/include','libc/musl/include')]+list(seen.values()),
 'sqlite3':['-DSQLITE_THREADSAFE=0','-DSQLITE_OMIT_LOAD_EXTENSION','-I'+C,C+'sqlite3.c','-o',D+'a.o'],'shell':['-I'+C,C+'shell.c','-o',D+'a.o'],'lua33':['-std=gnu99','-DLUA_COMPAT_5_3','-DLUA_USE_LINUX']+lua}
ct=sorted(glob.glob(I+'c-testsuite/tests/single-exec/*.c')); assert len(ct)==220,len(ct); U={'ctest220':['-w']+ct,'musl':U['musl'],'lua33':U['lua33']}
E=['cycles:u','cycles:k','instructions:k','page-faults','ex_ret_brn_misp:u','l2_cache_req_stat.ic_fill_miss:u','ls_dmnd_fills_from_sys.all:u']
sys.argv[1]=os.path.abspath(sys.argv[1]); os.makedirs(D,exist_ok=True); src=sys.argv[2]; B=sorted(os.listdir(src)); os.system(f'cp {src}/* {D}'); os.chdir(D); R=collections.defaultdict(list)
def run(b,u):
    p=subprocess.run(['taskset','-c','2','perf','stat','-x,','-e',','.join(E),D+b,'-w','-c']+U[u],capture_output=True,text=True); assert p.returncode==0,p.stderr[-300:]
    v=[l.split(',')[0] for l in p.stderr.strip().split('\n') if ',' in l]
    return [float(x) if x.replace('.','').isdigit() else None for x in v]
random.seed(3); raw=open(sys.argv[1]+'.raw','w',buffering=1)
print('start',B,file=raw)
for i in range(int(sys.argv[3])+1):
    for u in U:
        o=B[:]; random.shuffle(o)
        for b in o:
            v=run(b,u)
            for _ in range(5):
                if None not in v: break
                v=run(b,u)
            if i and None not in v: R[(u,b)].append(v); print(i,u,b,*(f'{x:.0f}' for x in v),file=raw)
f=open(sys.argv[1],'w')
for u in U:
    for b in B:
        v=R[(u,b)]; print(u,b,' '.join(f'{e}={sorted(x[j] for x in v)[len(v)//2]:.0f}' for j,e in enumerate(E)),file=f)
