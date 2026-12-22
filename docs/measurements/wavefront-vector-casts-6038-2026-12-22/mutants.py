import subprocess,os,shutil,sys
S='/tmp/claude-0/s/427407934193/scratchpad'; R='/home/user/buster'
C='src/buster/compiler/c_wavefront_c17_cold.c'; L='src/buster/compiler/c_wavefront_lower.c'
M=[(C,"const bool src_in_memory = src_vec || (wf_val_is_lval(src) && !wf_ty_is_bitfield(raw_ty));","const bool src_in_memory = src_vec || wf_val_is_lval(src);","bit-field taken as an object"),
(C,"const bool src_in_memory = src_vec || (wf_val_is_lval(src) && !wf_ty_is_bitfield(raw_ty));","const bool src_in_memory = true;","register taken as an address"),
(C,"wf_type_byte_size(eng, src_ty) == sz;","sz != 0u;","sizes not compared"),
(C,"        wf_emit_xmm_mem16_cold(eng, true, 0u, WF_REG_RBP, rslot + (int32_t)off);\n    }\n    return wf_val_pack(WF_REG_RBP, flags, vty, rslot);","        wf_emit_xmm_mem16_cold(eng, true, 0u, WF_REG_RBP, rslot);\n    }\n    return wf_val_pack(WF_REG_RBP, flags, vty, rslot);","wide lanes all to lane 0"),
(C,"const bool is_wide = esz > 8u;","const bool is_wide = false;","wide broadcast of 8 bytes"),
(C,"return is_post ? old : lv;\n}\n\n// -v","(void)is_post; return lv;\n}\n\n// -v","postfix gives the new value"),
(C,"wf_emit_vec_binop_cold(eng, is_inc ? WF_TOK_PLUS : WF_TOK_MINUS, old, one);","wf_emit_vec_binop_cold(eng, is_inc ? WF_TOK_PLUS : WF_TOK_PLUS, old, one);","-- adds"),
(C,"        wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, lbase, WF_REG_RBP, 0u, 0u, addr_slot));\n    }\n    wf_emit_rep_movsb_cold(eng, lbase","    }\n    wf_emit_rep_movsb_cold(eng, lbase","address not reloaded"),
(L,"const uint32_t elog2 = is_wide ? 4u : wf_ty_size_log2(ety);","const uint32_t elog2 = is_wide ? 3u : wf_ty_size_log2(ety);","constant subscript by 8"),
(L,"wf_mop_pack(WF_MOP_SHL_RI, 3u, ireg, 0u, 0u, 0u, 1)","wf_mop_pack(WF_MOP_SHL_RI, 3u, ireg, 0u, 0u, 0u, 0)","subscript by 8"),
(L,"result = wf_ty_is_vector(eng, ety) ? int_ty : 0u;","(void)ety; result = 0u;","static element elided"),
(L,"result = wf_ty_is_vector(eng, ety) ? int_ty : 0u;","(void)ety; result = int_ty;","static lanes taken as a vector"),
(L,"vec_int_ty != 0u ? vec_int_ty : ty, &p","vec_int_ty != 0u ? ty : ty, &p","static top level as a structure")]
def one(k):
    f,a,b,n=M[k]; d=f'{S}/mu{k}'; shutil.rmtree(d,ignore_errors=True); os.mkdir(d)
    for x in('src','tools','cmake'): shutil.copytree(f'{R}/{x}',f'{d}/{x}')
    for x in('build.sh','CMakeLists.txt'): shutil.copy(f'{R}/{x}',d)
    s=open(f'{d}/{f}').read(); assert s.count(a)==1,(n,s.count(a)); open(f'{d}/{f}','w').write(s.replace(a,b))
    r=subprocess.run(['bash',f'{S}/mkwf.sh',d,f'{d}/cc'],capture_output=True,text=True)
    if not os.path.exists(f'{d}/cc'): print(n,'NO BUILD',[x for x in r.stderr.split('\n') if 'error' in x][:2]); return
    r=subprocess.run([f'{R}/build/wf_gates','--fixture','values',f'{d}/cc','/usr/local/bin/clang'],cwd=R,capture_output=True,text=True)
    o=[x for x in (r.stdout+r.stderr).split('\n') if 'vector' in x][:2]
    print(n,'| CAUGHT' if r.returncode else '| MISSED',o[:1],flush=True); shutil.rmtree(d)
for k in map(int,sys.argv[1:]): one(k)
