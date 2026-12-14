import sys,collections
tag=sys.argv[1]; total=float(sys.argv[2]); g=collections.Counter(); tot=0; top=[]
for line in open(f'sym.{tag}.txt'):
    p,s=line.split()[:2]; p=float(p.rstrip('%')); tot+=p
    s=s.replace('.buster_split','')
    if s.startswith('tier1_'): k='tier1_* (selection, liveness, allocation, emission, frame)'
    elif s.startswith(('ir_','ssa_','dominators_','dataflow_')): k='ir_*, ssa_*, dominators_*, dataflow_* (lowering to the IR, promotion, passes, verification)'
    elif s.startswith('check_tier1_'): k='check_tier1_* (the unit stage, driver)'
    elif s.startswith(('x86_','size_branches','branch_sizing','unwind','object_','link_','emitted','emission','template_checks','instruction_is_valid')): k='x86_*, branch sizing, unwind, object (the shared tail and its checks)'
    elif s.startswith('__mem'): k='libc memset/memcpy/memcmp'
    else: k='front end, checker, lowering to the typed stream, the rest'
    g[k]+=p
print(tag, 'sampled %.1f%% of %.1f M instructions'%(tot,total))
for k,v in g.most_common(): print('  %5.1f%%  %7.1f M  %s'%(v,v*total/100,k))
