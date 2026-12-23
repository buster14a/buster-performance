import sys
R=sys.argv[1]+'/src/buster/compiler/c_wavefront_opt_'
F={
 'builtin-not-a-call':('b2_soa.c','    [WF_MOP2_X86_SYS] = { UINT32_C(0x00000004), UINT32_C(1) },','    [WF_MOP2_X86_SYS] = { UINT32_C(0x00000004), 0u },'),
 'list-not-remapped':('ir.c','fn->call_args[i] = wf_opt_ssa_remap_bf(id_map, nd, sentinel, b->call_args[i]);','fn->call_args[i] = b->call_args[i];'),
 'list-ignored':('ir.h','WF_IR_TR_B2_ROOT | WF_IR_TR_B2_SPECIAL_USES | WF_IR_TR_LIST) \\\n    BUSTER_WF_IR_OP(VEC_CMP','WF_IR_TR_B2_ROOT | WF_IR_TR_B2_SPECIAL_USES) \\\n    BUSTER_WF_IR_OP(VEC_CMP'),
 'liveness-misses-scatter':('b2_soa.c',' |\n                                    (uint64_t)_mm512_cmpeq_epi8_mask(vop, _mm512_set1_epi8((char)WF_IR_OP_VEC_SCATTER));',';'),
 'mask-move-dropped':('b2_soa.c','        cur_m = wf_b2_soa_push_m(cur_m, WF_MOP2_V_MASK,','        if (i % 2u == 0u) cur_m = wf_b2_soa_push_m(cur_m, WF_MOP2_V_MASK,'),
 'k7-allocatable':('b2_soa.c','BUSTER_WF_B2_K_ALLOC_MASK & 0x7Fu','BUSTER_WF_B2_K_ALLOC_MASK'),
 'k0-allocatable':('b2_layout.h','UINT16_C(0x00FE)','UINT16_C(0x00FF)'),
 'borrow-saves-16-bytes':('b2_soa.c','!vector ? 8u : wf_proto.has_wide ? 64u : 16u','!vector ? 8u : 16u'),
 'borrowed-mask-not-saved':('b2_soa.c','        wf_b2_soa_emit_spill_store(ec, width, tr, slot);\n','        if (tr < 48u) { wf_b2_soa_emit_spill_store(ec, width, tr, slot); }\n'),
 'result-may-take-a-source':('b2_soa.c','_mm512_cmplt_epu32_mask(st->end[b], vs)','_mm512_cmple_epu32_mask(st->end[b], vs)'),
 'scalar-in-upper-bank':('b2_edge.c','(wide ? UINT64_C(0xFFFF) << 32 : 0u)','(UINT64_C(0xFFFF) << 32)'),
 'edge-borrow-at-moved-width':('b2_edge.c','const uint8_t save_w = rclass != WF_B2_RC_XMM ? 8u : saves_wide ? 64u : 16u; // all that the register may hold','const uint8_t save_w = width < 8u ? 8u : width;'),
 'wide-slots-overlap':('b2_edge.c','(slot - wf_proto.wide_base) * 64u','(slot - wf_proto.wide_base) * 32u'),
 'edge-cycle-uses-k0':('b2_edge.c','const uint32_t temp_loc = (uint32_t)BUSTER_WF_B2_PHYS_REG_COUNT + (','const uint32_t temp_loc = copies[reader].rclass == WF_B2_RC_K ? BUSTER_WF_B2_KMASK_BASE : (uint32_t)BUSTER_WF_B2_PHYS_REG_COUNT + ('),
 'edge-carrier-is-k1':('b2_edge.c','tmp_r = BUSTER_WF_B2_KMASK_BASE; // k0, which holds no value','tmp_r = (uint8_t)(BUSTER_WF_B2_KMASK_BASE + 1u);'),
}
if len(sys.argv)<3: print('\n'.join(F)); sys.exit()
f,a,b=F[sys.argv[2]]; t=open(R+f).read(); assert t.count(a)==1,(t.count(a),a); t=t.replace(a,b)
if sys.argv[2]=='list-not-remapped':
    a2='''fn->call_args[i] = ((op & UINT32_C(0xC0000000)) == BUSTER_WF_IR_SSA_READ_TAG)
                                                   ? read_to_final[op & ~BUSTER_WF_IR_SSA_READ_TAG]
                                                   : op;'''
    assert t.count(a2)==1; t=t.replace(a2,'fn->call_args[i] = op;')
open(R+f,'w').write(t)
