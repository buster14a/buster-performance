# diff2.py DIR ROUNDS BASEFILE-PREFIX ARM N: cycles by function against the base profile (40 rounds in prof/out)
import re,sys,collections
def load(f,r):
    d={}
    for l in open(f):
        m=re.match(r'^\s*([\d,]+)\s+\[(.)\]\s+(.*?)\s*$',l)
        if m: d[m[3]]=d.get(m[3],0)+int(m[1].replace(',',''))/r/1e6
    return d
def stage(s):
    if s.startswith('wf_inl_'): return 'inliner'
    if s.startswith(('wf_b2_','wf_ke_','wf_opt_emit','wf_opt_enc','wf_encode','wf_opt_codegen','wf_opt_analyze')): return 'B2 and code'
    if s.startswith(('wf_opt_ssa','wf_opt_mod')): return 'SSA builder'
    if s.startswith(('wf_sink','wf_b1','wf_b1d')): return 'B1'
    if s.startswith('0x') : return 'kernel entry'
    if s.startswith('mem'): return 'memcpy and memset'
    return 'front end and checks'
d,r,arm,n=sys.argv[1],int(sys.argv[2]),sys.argv[3],int(sys.argv[4]); base=sys.argv[5] if len(sys.argv)>5 else None
E=('cycles','instructions','branch-misses')
Z={e:load(f'{d}/{base}.{e}.txt',r) if base else load(f'/home/user/w/bench2/prof/out/z.{e}.txt',40) for e in E}; A={e:load(f'{d}/{arm}.{e}.txt',r) for e in E}
T=collections.defaultdict(lambda:[0]*6)
for i,e in enumerate(E):
    for s,v in Z[e].items(): T[stage(s)][2*i]+=v
    for s,v in A[e].items(): T[stage(s)][2*i+1]+=v
print(f'{arm:24}{"cycles z":>9}{"arm":>8}{"diff":>7} |{"insn z":>8}{"arm":>8}{"diff":>7} |{"bmiss z":>8}{"arm":>7}{"diff":>7}')
for s,v in sorted(T.items(),key=lambda x:-x[1][1]): print(f'{s:24}{v[0]:9.1f}{v[1]:8.1f}{v[1]-v[0]:+7.1f} |{v[2]:8.1f}{v[3]:8.1f}{v[3]-v[2]:+7.1f} |{v[4]:8.2f}{v[5]:7.2f}{v[5]-v[4]:+7.2f}')
rows=sorted(((A['cycles'].get(s,0)-Z['cycles'].get(s,0),s) for s in set(A['cycles'])|set(Z['cycles'])),reverse=True)[:n]
for x,s in rows: print(f'{s[:40]:40} {Z["cycles"].get(s,0):7.2f} {A["cycles"].get(s,0):7.2f} {x:+6.2f} | insn {A["instructions"].get(s,0):6.2f} {A["instructions"].get(s,0)-Z["instructions"].get(s,0):+6.2f} | bmiss k {1000*A["branch-misses"].get(s,0):6.1f} {1000*(A["branch-misses"].get(s,0)-Z["branch-misses"].get(s,0)):+6.1f}')
