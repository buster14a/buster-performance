import sys
root,mode=sys.argv[1],sys.argv[2]
def sub(f,a,b,cnt=1):
    p=f"{root}/src/buster/compiler/{f}"; s=open(p).read(); assert s.count(a)==cnt,(f,a[:60],s.count(a)); open(p,"w").write(s.replace(a,b))
sub("engine.h","    uint32_t expr_cond_false_lbl;\n","    uint32_t expr_cond_false_lbl;\n    uint8_t proto_mode;\n    uint8_t proto_dbg;\n")
sub("cli.c","    eng->in_files = cli->in_files;\n","    eng->in_files = cli->in_files;\n    eng->proto_mode = cli->in_count == 77777u;\n    eng->proto_dbg = cli->in_count == 77778u;\n")
if "p" in mode:
    G="    if (BUSTER_UNLIKELY(eng->proto_dbg != 0u))\n    {\n        wf_proto_pos_cold(eng, %s);\n    }\n"
    sub("encode.c","static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint64_t idx, uint64_t mop)\n{\n",
        "BUSTER_WF_PRESERVE_COLD_OZ static void wf_proto_pos_cold(WfEngine* eng, uint64_t c)\n{\n    __asm__ volatile(\"\" : : \"r\"(eng), \"r\"(c) : \"memory\");\n}\n\nstatic inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint64_t idx, uint64_t mop)\n{\n"+G%"idx")
    sub("encode.c","static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint64_t mc, uint32_t lo, uint32_t hi)\n{\n","static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint64_t mc, uint32_t lo, uint32_t hi)\n{\n"+G%"mc")
    sub("encode.c","static inline __attribute__((always_inline)) void wf_store_mop_at(WfEngine* eng, uint32_t mc, uint32_t lo, WfVal place)\n{\n","static inline __attribute__((always_inline)) void wf_store_mop_at(WfEngine* eng, uint32_t mc, uint32_t lo, WfVal place)\n{\n"+G%"mc")
    sub("encode.c","static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)\n{\n    const uint32_t c = eng->mop_count;\n","static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)\n{\n    const uint32_t c = eng->mop_count;\n"+G%"c")
if "w" in mode:
    f="lower_walk_expr.c"
    st="eng->expr_io[0] = (uint64_t)p; eng->expr_io[1] = vtop; eng->expr_io[2] = (uint64_t)d_osp; eng->expr_io[3] = (uint64_t)slot; eng->expr_io[4] = (uint64_t)otop; eng->expr_os = os; wf_proto_action_cold(eng); p = (uint32_t)eng->expr_io[0]; vtop = eng->expr_io[1]; d_osp = (uint32_t)eng->expr_io[2]; slot = (uint32_t)eng->expr_io[3]; otop = (uint32_t)eng->expr_io[4]; os = eng->expr_os;"
    A="\n#if BUSTER_WF_WALK_MOPS && !BUSTER_WF_WALK_REST\n"
    sub(f,"                const uint8_t k = kinds[p];\n#if BUSTER_WF_WALK_IR\n",A+"                if (BUSTER_UNLIKELY(eng->proto_mode != 0u)) { "+st+" ik = kinds[p]; break; }\n#endif\n                const uint8_t k = kinds[p];\n#if BUSTER_WF_WALK_IR\n")
    sub(f,"                    if (BUSTER_LIKELY((ik | 1u) == WF_TOK_ARROW && ",A+"                    if (BUSTER_UNLIKELY(eng->proto_mode != 0u)) { "+st+" ik = kinds[p]; next_op = wf_op_lut32[ik]; more = (int32_t)next_op < 0; continue; }\n#endif\n                    if (BUSTER_LIKELY((ik | 1u) == WF_TOK_ARROW && ")
    sub(f,"                    WfApplied applied;\n",A+"                    if (BUSTER_UNLIKELY(eng->proto_mode != 0u)) { "+st+" continue; }\n#endif\n                    WfApplied applied;\n")
    p=f"{root}/src/buster/compiler/lower_walk_body.c"; s=open(p).read()
    i=s.index("        switch (k)\n"); 
    s=s[:i]+"#if !BUSTER_WF_WALK_IR\n        if (BUSTER_UNLIKELY(eng->proto_mode != 0u)) { eng->expr_io[0] = (uint64_t)p; eng->expr_io[1] = (uint64_t)ctrl_st; wf_proto_action_cold(eng); p = (uint32_t)eng->expr_io[0]; ctrl_st = (uint32_t)eng->expr_io[1]; continue; }\n#endif\n"+s[i:]
    open(p,"w").write(s)
    sub("lower.c","// 16-byte register-only return value (RAX = v,","BUSTER_WF_PRESERVE_COLD_OZ static void wf_proto_action_cold(WfEngine* eng)\n{\n    __asm__ volatile(\"\" : : \"r\"(eng) : \"memory\");\n}\n\n// 16-byte register-only return value (RAX = v,")
