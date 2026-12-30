import sys,re,shutil,subprocess as sp,os
n=int(sys.argv[1]); d=f'/tmp/z66/m{n}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/t'); shutil.copytree('/home/user/s6966/src',d+'/src')
C=d+'/src/buster/compiler/'
def sub(f,a,b,after=None):
    s=open(C+f).read(); i=s.index(after) if after else 0; j=s.index(a,i); s=s[:j]+b+s[j+len(a):]; open(C+f,'w').write(s)
G='    wf_maybe_flush_mops(eng);\n'
M=[lambda:sub('lower_walk_expr.c','(shape | full) == 0u','shape == 0u'),
 lambda:sub('lower.c',G,'','static WfVal wf_expr_postfix_slow_io_cold(WfEngine* eng)\n{'),
 lambda:sub('lower.c',G,'','static WfVal wf_expr_binop_io_cold(WfEngine* eng)\n{'),
 lambda:sub('lower.c',G,'','static WfVal wf_expr_sc_reduce_io_cold(WfEngine* eng)\n{'),
 lambda:sub('lower.c','        wf_maybe_flush_mops(eng);\n','','static uint32_t wf_emit_cleanup_top_cold(WfEngine* eng, uint32_t k)\n{'),
 lambda:sub('unit.c','if (eng->pipe_f64_retire != NULL)\n','if (false)\n','static bool wf_grow_f64_pool_cold'),
 lambda:sub('unit.c','memcpy(new_ld_hi, eng->f64_ld_hi, (size_t)live * sizeof(uint16_t));',';')]
M[n](); sp.run(['bash','/tmp/z66/bw.sh',d,d+'/w'])
r=sp.run(f'cd {d}/t; timeout 60 {d}/w --test > log 2>&1; echo rc $?; grep -E "FAIL|overflowed|differ|Segm" log | head -3 | cut -c1-140',shell=True,capture_output=True,text=True,executable='/bin/bash'); print(n,r.stdout.replace('\n',' | '),r.stderr[:100])
