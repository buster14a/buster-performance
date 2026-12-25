import os,subprocess,sys,concurrent.futures as cf
S=os.environ['S']; F='src/buster/compiler/c_wavefront_opt_b2_order.c'; src=open(F).read()
M=[('control',None,None),
 ('an edge into a header is like any other','const uint32_t ahead = there == to + 1u ? parent[to + 1u] : there;','const uint32_t ahead = there;'),
 ('a later parent replaces an earlier one','            wf_b2_nest_loop(parent, deepest, around);\n        }\n        if (sc > 2u)','            parent[deepest] = around;\n        }\n        if (sc > 2u)'),
 ('a block in front of the header is let in','ok = deepest <= ri + 1u;','ok = true;'),
 ('B1 flag ignored','(BUSTER_WF_IR_FN_ACYCLIC | BUSTER_WF_IR_FN_HAS_IRREDUCIBLE)) == 0u && fn->succ_count','BUSTER_WF_IR_FN_ACYCLIC) == 0u && fn->succ_count'),
 ('a jump to itself is no loop','return to <= ri ? to + 1u : ahead;','return to < ri ? to + 1u : ahead;'),
 ('blocks of inner loops not counted','count[up] += count[deepest];','count[up] += 0u;'),
 ('third and later successors ignored','        if (sc > 2u)\n','        if (sc > 99u)\n'),
 ('dead blocks keep an old depth','if (rpo_count < fn->block_count)','if (false)'),
 ('an inner parent is skipped when merging','        if (next < around)\n','        if (next == 0u)\n')]
def run(i):
    name,a,b=M[i]; d=f'{S}/step1/m{i}'; os.makedirs(d+'/buster/compiler',exist_ok=True); t=src
    if a:
        assert t.count(a)==1,(name,t.count(a)); t=t.replace(a,b)
    open(d+'/buster/compiler/c_wavefront_opt_b2_order.c','w').write(t)
    c=subprocess.run(['clang','-std=c17','-O1','-march=native','-fno-strict-aliasing','-Wno-everything','-I'+d,'-Isrc','-Itools/wavefront','tools/wavefront/wf_opt_b2_test.c','-o',d+'/t','-lm'],capture_output=True,text=True)
    if c.returncode: return name,'BUILD FAILED',c.stderr[:300]
    r=subprocess.run([d+'/t','--self-test'],capture_output=True,text=True)
    why=[l for l in (r.stderr or '').split('\n') if 'FAIL' in l][:1]
    return name,'exit %d'%r.returncode,(why or [''])[0][:190]
with cf.ThreadPoolExecutor(4) as ex:
    for r in ex.map(run,range(len(M))): print('%-45s %s  %s'%r)
