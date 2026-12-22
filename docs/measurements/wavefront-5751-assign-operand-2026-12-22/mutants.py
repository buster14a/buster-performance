import sys,shutil,os,subprocess
S='/tmp/claude-0/s/755540456502/scratchpad'; R='/home/user/buster'
C='src/buster/compiler/c_wavefront_c17_cold.c'; L='src/buster/compiler/c_wavefront_lower.c'
M={
'step':(C,'    wf_emit_xmm_mov_gp_cold(eng, true, is_f64, 0u, src_gp);\n    wf_emit_raw_cold(eng, b, 18u);','    wf_emit_movabs_i64_cold(eng, WF_REG_R11, 1u);\n    wf_emit_xmm_mov_gp_cold(eng, true, is_f64, 0u, src_gp);\n    wf_emit_raw_cold(eng, b, 18u);'),
'f32step':(C,'is_f64 ? 54u : 25u','is_f64 ? 54u : 26u'),
'tobool':(C,'    wf_emit_raw_cold(eng, b, 9u);','    wf_emit_raw_cold(eng, b, 9u);\n    if (dst_gp != WF_REG_R11) { wf_emit_movabs_i64_cold(eng, WF_REG_R11, 1u); }'),
'boolnan':(C,'invert ? 0x00u : 0x04u','invert ? 0x00u : 0x01u'),
'i2f':(C,'                wf_emit_raw_cold(eng, cvt, 5u);\n                wf_emit_xmm_mov_gp_cold(eng, false, dst_f64, 0u, dst_gp);','                wf_emit_raw_cold(eng, cvt, 5u);\n                wf_emit_movabs_i64_cold(eng, WF_REG_R11, 1u);\n                wf_emit_xmm_mov_gp_cold(eng, false, dst_f64, 0u, dst_gp);'),
'u2f':(C,'                wf_emit_raw_cold(eng, seq, 30u);','                wf_emit_raw_cold(eng, seq, 30u);\n                wf_emit_movabs_i64_cold(eng, WF_REG_R11, 1u);'),
'u2fround':(C,'(uint8_t)(0xC8u | dst_lo), 0x01u','(uint8_t)(0xC8u | dst_lo), 0x00u'),
'f2u':(C,'(uint8_t)(0xE8u | dst_lo), 0x3Fu','(uint8_t)(0xE8u | dst_lo), 0x3Eu'),
'bits':(C,'        if (is_uns && bw <= 31u)\n        {','        if (is_uns && bw > 31u && dst_reg != WF_REG_R11)\n        {\n            wf_emit_movabs_i64_cold(eng, WF_REG_R11, 1u);\n        }\n        if (is_uns && bw <= 31u)\n        {'),
'q2b':(C,'const uint8_t hi = wf_bitfield_scratch_cold((1u << dst_reg) | (1u << sbase));','const uint8_t hi = WF_REG_R11;'),
'q2f':(C,'(UINT32_C(1) << WF_REG_RDI) | (UINT32_C(1) << WF_REG_R8) |\n                                                (UINT32_C(1) << WF_REG_R9)','(UINT32_C(1) << WF_REG_R8) |\n                                                (UINT32_C(1) << WF_REG_R9)'),
'q2fr11':(C,'(UINT32_C(1) << WF_REG_R10) |\n                                                (UINT32_C(1) << WF_REG_R11)) &','(UINT32_C(1) << WF_REG_R10)) &'),
}
names=sys.argv[1:] or list(M)
def go(n):
    d=f'{S}/mut/{n}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    subprocess.run(f'cp -r {R}/src {R}/tools {R}/cmake {R}/build.sh {R}/CMake* {d}/',shell=True,check=True)
    f,a,b=M[n]; t=open(f'{d}/{f}').read(); assert t.count(a)==1,(n,t.count(a)); open(f'{d}/{f}','w').write(t.replace(a,b))
    r=subprocess.run([f'{S}/mk.sh',d,f'{S}/wf-m-{n}'],capture_output=True,text=True)
    if r.returncode: print(n,'BUILD',r.stderr[-300:])
from concurrent.futures import ThreadPoolExecutor
with ThreadPoolExecutor(4) as e: list(e.map(go,names))
