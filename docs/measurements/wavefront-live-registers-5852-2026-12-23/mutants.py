import shutil,subprocess
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/048499011285/scratchpad'; R='/home/user/buster'; L='src/buster/compiler/c_wavefront_lower.c'; C='src/buster/compiler/c_wavefront_c17_cold.c'
M={'addr':(L,'    if ((is_assign || is_struct) &&','    if (is_struct &&'),'struct':(L,'    if ((is_assign || is_struct) &&','    if (is_assign &&'),
'wrap':(L,'(rv_bit & BUSTER_WF_DEEP_REGS) != 0u && (lv_bit','(rv_bit & 0u) != 0u && (lv_bit'),'slot4':(L,' && (lv_bit & BUSTER_WF_VOLATILE_REGS) == 0u);',' && (lv_bit & 0u) == 0u);'),
'index':(L,'const bool deep = breg == WF_REG_RDX || breg == WF_REG_RCX || breg == WF_REG_RAX;','const bool deep = breg == WF_REG_RAX;'),
'i128r':(C,'(wf_val_reg(rhs) == WF_REG_RSI || wf_val_reg(rhs) == WF_REG_RDI))\n        {\n            rhs','(wf_val_reg(rhs) == WF_REG_RSP))\n        {\n            rhs'),
'i128l':(C,'const bool hi_first = lbase == WF_REG_RSI;','const bool hi_first = false;'),
'fix':(C,'(UINT32_C(1) << WF_REG_RDX) | (UINT32_C(1) << WF_REG_RSI) |\n                                           (UINT32_C(1) << WF_REG_RDI) |','(UINT32_C(1) << WF_REG_RDX) |'),
'step':(L,'if (BUSTER_UNLIKELY(kind != WF_TOK_ASSIGN && lhs_lval && (','if (BUSTER_UNLIKELY(false && lhs_lval && (')}
def go(n):
    d=f'{S}/mut/{n}'; shutil.rmtree(d,ignore_errors=True); shutil.copytree(R+'/src',d+'/src'); shutil.copytree(R+'/tools/wavefront',d+'/tools/wavefront')
    f,a,b=M[n]; t=open(f'{d}/{f}').read()
    if t.count(a)!=1: return f'{n} pattern {t.count(a)}'
    open(f'{d}/{f}','w').write(t.replace(a,b))
    r=subprocess.run([f'{S}/mk.sh',d,f'{S}/m-{n}'],capture_output=True,text=True)
    if r.returncode: return n+' BUILD '+r.stderr[-300:]
    r=subprocess.run(f'''{S}/m-{n} -c {R}/tests/wavefront/values/deep_operand.c -o {S}/m-{n}.do.o && clang -w {S}/m-{n}.do.o {R}/tests/wavefront/values/deep_operand_main.c -no-pie -o {S}/m-{n}.x && {S}/m-{n}.x > {S}/m-{n}.txt; echo rc=$?; diff {S}/m-{n}.txt {S}/do.ref | grep -c '^>' ''',shell=True,capture_output=True,text=True)
    return n+' '+r.stdout.replace('\n',' ')
with ThreadPoolExecutor(4) as e:
    for r in e.map(go,M): print(r,flush=True)
