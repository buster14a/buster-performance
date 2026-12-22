#!/usr/bin/env python3
# stages.py DRIVER MAP SAMPLES...: user samples of the whole driver, each address given to one stage by its section or function
import sys,re,subprocess,bisect,collections
drv,mp=sys.argv[1:3]
S=[]
for l in subprocess.run(['nm','-S','--defined-only',drv],capture_output=True,text=True).stdout.splitlines():
    f=l.split()
    if len(f)==4 and f[2] in 'tTwWi': S.append((int(f[0],16),int(f[1],16),f[3]))
S.sort(); A=[s[0] for s in S]
R=[]; t=open(mp).read().split('\n')
for i,l in enumerate(t):
    m=re.match(r'^ (\.text[.\w]*)\s*(?:0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+))?',l)
    if m:
        a,z,o=m.group(2),m.group(3),m.group(4)
        if a is None and i+1<len(t):
            q=re.match(r'^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)',t[i+1])
            if q: a,z,o=q.groups()
        if a and int(z,16): R.append((int(a,16),int(z,16),m.group(1),'driver' if o.startswith('/tmp') else 'libc'))
R.sort(); RA=[r[0] for r in R]
def where(ip):
    k=bisect.bisect_right(A,ip)-1; fn=S[k][2] if k>=0 and ip<S[k][0]+max(S[k][1],1) else '?'
    j=bisect.bisect_right(RA,ip)-1; se,ob=(R[j][2],R[j][3]) if j>=0 and ip<R[j][0]+R[j][1] else ('?','?')
    return fn,se,ob
def stage(fn,se,ob):
    if fn in('memset','memmove','memcpy') or re.match(r'__mem(set|move|cpy)',fn): return 'memset and memmove'
    if ob=='libc' and not fn.startswith('wf_'): return 'libc, start and exit'
    if re.match(r'wf_b2_soa_(live|dce)|wf_b2_.*(live|dce|rpo|order|loop_depth)',fn): return 'B2: K-LiveDCE'
    if re.match(r'wf_b2_soa_(match|try_match|rmw|push|fold)|wf_b2_match',fn): return 'B2: K-Match'
    if fn.startswith('wf_b2_'): return 'B2: K-RA'
    if re.match(r'wf_ke_|wf_opt_emit',fn): return 'K-Emit'
    if re.match(r'wf_opt_enc|wf_enc_job',fn): return 'encoder'
    if fn.startswith('wf_opt_codegen') or fn=='wf_opt_lower_captured_fallback_fn': return 'rows to columns, relocations, symbols, data'
    if se=='.text.wf_opt_ssa' or re.match(r'wf_opt_(ssa|compute_dom|analyze)|wf_opt_ir_(fin|dom|scc)',fn): return 'names across blocks'
    if se=='.text.wf_opt_b1' or re.match(r'wf_b1|wf_sink|wf_b1d|wf_ir_type',fn): return 'B1 lowering'
    if fn.startswith('wf_opt_'): return 'capture and side tables'
    if re.match(r'wf_(build_elf|write_elf|fold_local_text|eh_|finish_func_sym|elf_)',fn): return 'front end and ELF'
    if se in('.text.wf_hot_fe','.text.wf_warm_fe'): return 'front end and ELF'
    if se in('.text.wf_hot_be','.text.wf_warm_be','.text.wf_hot_enc'): return '-O0 lowering, for its checks'
    if re.match(r'wf_(lower_(function|stmt|local|if|expr)|emit_|eval_(expr|direct|call)|expr_|postfix_|flush_and|if_skip|scan_addr|bind_params|is_addr_taken|stmt_)',fn): return '-O0 lowering, for its checks'
    return 'front end and ELF' if fn.startswith('wf_') else 'other'
if __name__=='__main__':
    C=collections.defaultdict(collections.Counter); top=collections.defaultdict(collections.Counter); meta={}
    for fn in sys.argv[3:]:
        for l in open(fn):
            f=l.split()
            if l.startswith('# event'): meta[f[2]]=(int(f[5]),int(f[7]))
            if l[0]=='#' or len(f)!=3: continue
            ip=int(f[1],16); w=where(ip); s=stage(*w) if ip<1<<47 else 'kernel'; C[f[0]][s]+=int(f[2]); top[f[0]][(s,w[0],w[1])]+=int(f[2])
    for ev in C:
        p,r=meta[ev]; tot=sum(C[ev].values()); print('== %s: %.2f M a run'%(ev,tot*p/r/1e6))
        for s,n in C[ev].most_common(): print('   %-40s %8.2f M  %5.1f%%'%(s,n*p/r/1e6,100*n/tot))
    if '-v' in sys.argv or True:
        ev=list(C)[0]; p,r=meta[ev]; tot=sum(C[ev].values())
        print('== the largest functions of',ev)
        for (s,f,se),n in top[ev].most_common(70): print('   %-36s %-50s %-18s %5.2f%%'%(s,f[:50],se,100*n/tot))
