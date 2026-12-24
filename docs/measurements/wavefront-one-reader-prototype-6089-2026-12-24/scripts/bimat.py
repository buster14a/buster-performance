#!/usr/bin/env python3
# bimat.py CC OPT [MAIN] [-O LEVEL]: each builtin with each operand kind in each argument, and with too few or too many of them.
import sys,subprocess,re,os,multiprocessing as mp,collections
sys.path.insert(0,'/tmp/claude-0/s/895168080754/scratchpad/tools')
S='/tmp/claude-0/s/895168080754/scratchpad'; a=sys.argv[1:]; level='-O2'
if '-O' in a: i=a.index('-O'); level=a[i+1]; del a[i:i+2]
cc,opt=a[0],a[1]; main=a[2] if len(a)>2 else None; D=S+'/bm'; os.makedirs(D,exist_ok=True)
src=open(S+'/tools/errmat.py').read(); ns={}
exec(src[src.index("PRE='''"):src.index("B=['+'")],ns); PRE=ns['PRE']+'extern volatile void vobj; void barrier(void); typedef long L4 __attribute__((vector_size(32))); L4 l4; long long ll2;\n'; K=dict(ns['K']); K.update(voidobj='vobj',voidcast='(void)0',empty='')
B={}
for n in 'ctz clz popcount popcountl ctzll clzll popcountll'.split(): B['__builtin_'+n]=['ul']
for n in 'bswap16 bswap32 bswap64 signbit signbitf signbitl floor ceil prefetch assume strlen alloca'.split(): B['__builtin_'+n]=['ul' if n[0]=='b' else 'd' if n[0] in 'sfc' and n!='strlen' else 'p' if n=='prefetch' else 'ccp' if n=='strlen' else '1']
B.update(__builtin_expect=['i','1'],__builtin_prefetch=['p','0','3'],__builtin_nan=['""'],__builtin_nanf=['""'],__builtin_nanl=['""'],__builtin_inf=[],__builtin_inff=[],__builtin_huge_val=[],__builtin_complex=['d','d'],
  __builtin_rotateleft32=['i','3'],__builtin_rotateright64=['ul','3'],__builtin_add_overflow=['i','2','p'],__builtin_mul_overflow=['i','2','p'],__builtin_sub_overflow=['i','2','p'],
  __builtin_memcpy=['p','ccp','8'],__builtin_memmove=['p','ccp','8'],__builtin_memset=['p','0','8'],__builtin_memcmp=['p','ccp','8'],__builtin_frame_address=['0'],__builtin_trap=[],__builtin_unreachable=[],
  __builtin_shufflevector=['v','v','0','1','2','3'],__builtin_cpu_supports=['"avx2"'],
  __atomic_load_n=['p','5'],__atomic_store_n=['p','1','5'],__atomic_exchange_n=['p','1','5'],__atomic_fetch_add=['p','1','5'],__atomic_fetch_xor=['p','1','5'],__atomic_add_fetch=['p','1','5'],__atomic_compare_exchange_n=['p','p','1','0','5','5'],
  __atomic_thread_fence=['5'],__atomic_signal_fence=['5'],__sync_synchronize=[])
for n in 'pmuludq128 pshufb128 sha1nexte sha1msg1 sha1msg2 sha256msg1 sha256msg2'.split(): B['__builtin_ia32_'+n]=['v','v']
B.update(__builtin_ia32_palignr128=['v','v','3'],__builtin_ia32_sha1rnds4=['v','v','2'],__builtin_ia32_sha256rnds2=['v','v','v'],__builtin_ia32_pshufd=['v','27'],__builtin_ia32_psllqi128=['v','3'],__builtin_ia32_psrlqi128=['v','i'],
  __builtin_ia32_pmovmskb128=['v'],__builtin_ia32_pmovmskb256=['l4'],__builtin_ia32_ptestz256=['l4','l4'],__builtin_ia32_insert128i256=['l4','v','1'],__builtin_ia32_ucmpb512_mask=['lv','lv','1','ul'],__builtin_ia32_vpermi2varqi512=['lv','lv','lv'],
  __builtin_ia32_selectb_512=['ul','lv','lv'],__builtin_ia32_loaddquqi512_mask=['cp','lv','ul'],__builtin_ia32_tzcnt_u32=['i'],__builtin_ia32_tzcnt_u64=['ul'],__builtin_ia32_bzhi_si=['i','3'],__builtin_ia32_bzhi_di=['ul','3'],__builtin_ia32_kmovq=['ul'],
  __builtin_ia32_kortestzdi=['ul','ul'],__builtin_ia32_xgetbv=['0'],__builtin_nondeterministic_value=['i'])
def units():
    for b,g in B.items():
        for un,wrap in (('stmt','%s;'),('value','i = (int)(%s);') if not any(w in b for w in ('pmulu','pshufb','sha','palign','pshufd','psllq','psrlq','insert','permi2','select','loadd','shufflev')) else ('value','sink(%s);')):
            if un=='value' and b in ('__builtin_prefetch','__builtin_assume','__builtin_trap','__builtin_unreachable','__atomic_store_n','__atomic_thread_fence','__atomic_signal_fence','__sync_synchronize'): continue
            for k in range(len(g)):
                for n,x in K.items(): yield f'{b} {un} arg{k} {n}',wrap%f'{b}({", ".join(g[:k]+[x]+g[k+1:])})'
            for k in range(len(g)): yield f'{b} {un} only {k}',wrap%f'{b}({", ".join(g[:k])})'
            for x in ('1','p','vfn()','nope','1 2',')','('): yield f'{b} {un} more {x}',wrap%f'{b}({", ".join(g+[x])})'
            yield f'{b} {un} nocomma',wrap%f'{b}({" ".join(g)})'
            yield f'{b} {un} noparen',wrap%b; yield f'{b} {un} open',wrap%f'{b}({", ".join(g)}'; yield f'{b} {un} trailing',wrap%f'{b}({", ".join(g)},)'
def run(d,p,o):
    r=subprocess.run(d+['-w','-c',p,'-o',o],capture_output=True,text=True); return r.returncode,re.sub(r'^.*compile failed \([^)]*\): ','',r.stderr.split('\n')[0])[:120]
def work(x):
    name,u=x; p=f'{D}/{os.getpid()}.c'; open(p,'w').write(PRE+f'long tst(void) {{ {u} return 0; }}\n'); A=run([cc],p,p+'.a'); B=run([opt,level],p,p+'.b'); M=run([main,level],p,p+'.m') if main else (-1,'')
    return name,u,A,B,M
if __name__=='__main__':
    with mp.Pool(4) as pool: res=pool.map(work,units(),chunksize=16)
    print(len(res),'units,',sum(r[2][0]==1 for r in res),'refused by cc'); k=collections.defaultdict(list)
    for name,u,A,B,M in res:
        if A[0] not in(0,1) or B[0] not in(0,1): k[('crash',f'cc {A} opt {B}')].append((name,u,A,B,M))
        elif A[0]!=B[0]: k[('opt accepts' if A[0] else 'only opt refuses',(A if A[0] else B)[1])].append((name,u,A,B,M))
        elif A[0] and A[1]!=B[1]: k[('other message',B[1])].append((name,u,A,B,M))
    for (c,m),v in sorted(k.items(),key=lambda x:(x[0][0],-len(x[1]))):
        same=sum(x[4]==x[3] for x in v); d=[x for x in v if x[4]!=x[3]]; print(f'{len(v):5} {c}: {m}   (main the same: {same})')
        if d: print('        '+'; '.join(x[0] for x in d)[:300]); print('        ',d[0][1],'| main',d[0][4])
