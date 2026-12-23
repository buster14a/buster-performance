import re,sys
R=sys.argv[1]+'/src/buster/compiler/c_wavefront_opt_'
def edit(name,subs):
    p=R+name; t=open(p).read()
    for a,b,*n in subs:
        want=n[0] if n else 1
        c=t.count(a)
        assert c==want,(name,c,want,a[:90])
        t=t.replace(a,b)
    open(p,'w').write(t)
# ---- IR: three appended opcodes, and a trait for "has an operand list"
edit('ir.h',[
 ('    WF_IR_TR_I128_HELPER = 1u << 29,\n','    WF_IR_TR_I128_HELPER = 1u << 29,\n    WF_IR_TR_LIST = 1u << 30, // PROTO: operands in call_args\n'),
 ('BUSTER_WF_IR_OP(VEC_BIN, "vec.bin", 2u, WF_IR_RT_VEC, BUSTER_WF_IR_OT2(WF_IR_OT_SAME_RESULT, WF_IR_OT_SAME_RESULT), WF_IR_TR_REMAP_OP0 | WF_IR_TR_REMAP_OP12 | WF_IR_TR_PURE)',
  'BUSTER_WF_IR_OP(VEC_BIN, "vec.bin", 2u, WF_IR_RT_VEC, BUSTER_WF_IR_OT2(WF_IR_OT_SAME_RESULT, WF_IR_OT_SAME_RESULT), WF_IR_TR_REMAP_OP0 | WF_IR_TR_REMAP_OP12 | WF_IR_TR_PURE) \\\n'
  '    BUSTER_WF_IR_OP(VEC_STORE, "vec.store", 3u, WF_IR_RT_VOID, BUSTER_WF_IR_OT3(WF_IR_OT_PTR, WF_IR_OT_VEC, WF_IR_OT_MASK_OR_I64), WF_IR_TR_REMAP_OP0 | WF_IR_TR_REMAP_OP12 | WF_IR_TR_WRITES_MEMORY | WF_IR_TR_BARRIER | WF_IR_TR_B2_ROOT | WF_IR_TR_PLAIN_TEXT) \\\n'
  '    BUSTER_WF_IR_OP(VEC_GATHER, "vec.gather", 3u, WF_IR_RT_VEC, BUSTER_WF_IR_OT3(WF_IR_OT_PTR, WF_IR_OT_VEC, WF_IR_OT_MASK_OR_I64), WF_IR_TR_REMAP_OP0 | WF_IR_TR_REMAP_OP12 | WF_IR_TR_READS_MEMORY | WF_IR_TR_PLAIN_TEXT) \\\n'
  '    BUSTER_WF_IR_OP(VEC_SCATTER, "vec.scatter", 0u, WF_IR_RT_VOID, BUSTER_WF_IR_OT0, WF_IR_TR_WRITES_MEMORY | WF_IR_TR_BARRIER | WF_IR_TR_B2_ROOT | WF_IR_TR_B2_SPECIAL_USES | WF_IR_TR_LIST)'),
 ('WF_IR_OP_COUNT == 87,','WF_IR_OP_COUNT == 90,'),
])
t=open(R+'ir.h').read()
for op in ('CALL, "call"','CALL_IND, "call.ind"','CALL_HELPER, "call.helper"'):
    i=t.index('BUSTER_WF_IR_OP('+op); j=t.index('WF_IR_TR_B2_SPECIAL_USES)',i); t=t[:j]+'WF_IR_TR_B2_SPECIAL_USES | WF_IR_TR_LIST)'+t[j+len('WF_IR_TR_B2_SPECIAL_USES)'):]
open(R+'ir.h','w').write(t)
edit('ir.c',[('static const uint8_t wf_ir_op_result_tbl[WF_IR_OP_COUNT] = {','// PROTO: whether OP has its operands in call_args.\nstatic inline bool wf_ir_op_has_list(uint8_t op)\n{\n    return op < WF_IR_OP_COUNT && (wf_ir_op_traits[op] & WF_IR_TR_LIST) != 0u;\n}\n\nstatic const uint8_t wf_ir_op_result_tbl[WF_IR_OP_COUNT] = {')])
edit('verify.c',[('            case WF_IR_OP_CALL:\n            case WF_IR_OP_CALL_HELPER:\n            {\n                const uint32_t sid = aux->alias_id;',
'''            case WF_IR_OP_VEC_SCATTER:
            {
                const uint32_t off = wf_ir_aux_lo(aux->imm_u64);
                const uint32_t cnt = wf_ir_aux_hi(aux->imm_u64);
                if (cnt != 4u || off + cnt > fn->call_arg_count)
                {
                    wf_verify_fail(res, WF_VERIFY_ERR_OPERAND_RANGE, fi, bb, iid, "scatter without its four operands");
                }
                for (uint32_t k = 0u; k < 4u && res->ok; k += 1u)
                {
                    wf_verify_check_use_dom(res, fn, dt, inst_bb, fi, bb, iid, fn->call_args[off + k]);
                }
                if (res->ok && (fn->insts[fn->call_args[off]].ty != WF_IR_TY_PTR || !wf_ir_type_is_vec(fn->insts[fn->call_args[off + 1u]].ty) ||
                                !wf_ir_type_is_vec(fn->insts[fn->call_args[off + 2u]].ty) || !wf_ir_type_is_mask(fn->insts[fn->call_args[off + 3u]].ty)))
                {
                    wf_verify_fail(res, WF_VERIFY_ERR_TYPE_MISMATCH, fi, bb, iid, "scatter operands of other types");
                }
                break;
            }
            case WF_IR_OP_CALL:
            case WF_IR_OP_CALL_HELPER:
            {
                const uint32_t sid = aux->alias_id;''')])
edit('ir_text.c',[
 ('            case WF_IR_OP_VEXTRACT_LANE:\n                wf_ir_out_str(ob, " ", 1u);','''            case WF_IR_OP_VEC_SCATTER:
                wf_ir_out_cstr(ob, " (");
                for (uint32_t k = 0u; k < wf_ir_aux_hi(aux->imm_u64); k += 1u)
                {
                    wf_ir_out_cstr(ob, k != 0u ? ", " : "");
                    wf_ir_out_val(ob, fn->call_args[wf_ir_aux_lo(aux->imm_u64) + k]);
                }
                wf_ir_out_cstr(ob, ")");
                break;
            case WF_IR_OP_VEXTRACT_LANE:\n                wf_ir_out_str(ob, " ", 1u);'''),
 ('                case WF_IR_OP_CALL:\n                case WF_IR_OP_CALL_HELPER:\n                {\n                    const uint32_t sid = wf_ir_parse_sym_ref(lx, mod);','''                case WF_IR_OP_VEC_SCATTER:
                {
                    uint32_t off = 0u;
                    uint32_t cnt = 0u;
                    body_ok = wf_ir_parse_call_arglist(lx, &tmp, &off, &cnt);
                    aux->imm_u64 = wf_ir_aux_pack(off, cnt);
                    break;
                }
                case WF_IR_OP_CALL:\n                case WF_IR_OP_CALL_HELPER:\n                {\n                    const uint32_t sid = wf_ir_parse_sym_ref(lx, mod);'''),
])
# ---- layout: four banks of 16, new operations from 192, wide slots
edit('b2_layout.h',[
 ('#define BUSTER_WF_B2_KMASK_BASE 32u','#define BUSTER_WF_B2_HIGH_BASE 32u // PROTO: zmm16..zmm31\n#define BUSTER_WF_B2_KMASK_BASE 48u'),
 ('#define BUSTER_WF_B2_PHYS_REG_COUNT 40u','#define BUSTER_WF_B2_PHYS_REG_COUNT 56u\n#define BUSTER_WF_B2_K7 55u'),
 ('    else if (preg < 32u)\n    {\n        rc = WF_B2_RC_XMM;\n    }\n    else if (preg < 40u)','    else if (preg < 48u)\n    {\n        rc = WF_B2_RC_XMM;\n    }\n    else if (preg < 56u)'),
 ('    WF_MOP2_OP_COUNT = 128,\n','    WF_MOP2_OP_COUNT = 128,\n    // PROTO: at most three sources each\n    WF_MOP2_V_STORE = 192,   // [src0 + disp]{src2} = src1\n    WF_MOP2_V_GATHER = 193,  // dst = [src0 + src1 * 4]{k7}; destroys k7\n    WF_MOP2_V_SCATTER = 194, // [src0 + src1 * 4]{k7} = src2; destroys k7\n    WF_MOP2_V_MASK = 195,    // k7 = src0 or, as for ARG_MOV, its slot or constant\n    WF_MOP2_OP_SPACE = 256,\n'),
 ('    uint32_t spill_slot_count;\n    uint32_t frame_bytes;\n    uint32_t static_alloca_bytes;\n','    uint32_t spill_slot_count;\n    uint32_t frame_bytes;\n    uint32_t static_alloca_bytes;\n    uint32_t wide_base;        // PROTO: slots from here on are 64 bytes, in an area of their own\n    uint32_t wide_slot_count;  // the values\'\n    uint32_t wide_frame_slots; // with the emergency ones\n'),
])
# ---- edge moves
edit('b2_edge.c',[
 ('typedef struct WfB2ParCopy WfB2ParCopy;','''// PROTO: one function's facts, which a real change would put in the context.
typedef struct WfB2Proto WfB2Proto;
struct WfB2Proto
{
    uint32_t wide_base;
    uint32_t wide_count;
    uint32_t wide_borrowed;
    uint16_t k_alloc;
    bool has_wide;
};
static WfB2Proto wf_proto = { .k_alloc = BUSTER_WF_B2_K_ALLOC_MASK };

// The registers that a value of class RC may have, as a set over all four banks.
static inline uint64_t wf_b2_class_set(uint8_t rc, bool wide)
{
    return rc == WF_B2_RC_XMM ? (UINT64_C(0xFFFF) << 16) | (wide ? UINT64_C(0xFFFF) << 32 : 0u)
           : rc == WF_B2_RC_K ? (uint64_t)wf_proto.k_alloc << 48
                              : (uint64_t)BUSTER_WF_B2_GPR_ALLOC_MASK;
}

// The register to take of SET: a wide value's from the upper bank while there is one.
static inline uint8_t wf_b2_pick(uint64_t set, bool wide)
{
    const uint64_t high = set & (UINT64_C(0xFFFF) << 32);
    return (uint8_t)__builtin_ctzll(wide && high != 0u ? high : set);
}

typedef struct WfB2ParCopy WfB2ParCopy;'''),
 ('    const uint32_t base = (static_alloca_bytes + 15u) & ~15u;\n    return -(int32_t)(base + ((uint32_t)slot + 1u) * 16u);','    const uint32_t base = (static_alloca_bytes + 15u) & ~15u;\n    return slot >= wf_proto.wide_base ? (int32_t)((slot - wf_proto.wide_base) * 64u) : -(int32_t)(base + ((uint32_t)slot + 1u) * 16u);'),
 ('    const uint16_t save_s = (uint16_t)(scratch_slot + 1u);\n    uint8_t tmp_r = BUSTER_WF_B2_REG_NONE;\n    const uint32_t base_r = rclass == WF_B2_RC_XMM ? BUSTER_WF_B2_XMM_BASE\n                                                   : (rclass == WF_B2_RC_K ? BUSTER_WF_B2_KMASK_BASE : 0u);\n    const uint16_t amask = rclass == WF_B2_RC_XMM ? BUSTER_WF_B2_XMM_ALLOC_MASK\n                                                  : (rclass == WF_B2_RC_K ? BUSTER_WF_B2_K_ALLOC_MASK\n                                                                          : BUSTER_WF_B2_GPR_ALLOC_MASK);\n    const uint16_t busy = (uint16_t)((live_reg_mask >> base_r) & 0xFFFFu);\n    const uint16_t free_m = (uint16_t)(amask & (uint16_t)(~busy));',
  '    const bool saves_wide = rclass == WF_B2_RC_XMM && wf_proto.has_wide;\n    const uint16_t save_s = (uint16_t)(saves_wide ? wf_proto.wide_base + wf_proto.wide_count + 1u : scratch_slot + 1u);\n    const uint8_t save_w = rclass != WF_B2_RC_XMM ? 8u : saves_wide ? 64u : 16u; // all that the register may hold\n    uint8_t tmp_r = BUSTER_WF_B2_REG_NONE;\n    const uint64_t free_m = wf_b2_class_set(rclass, width > 16u) & ~live_reg_mask;'),
 ('    if (free_m != 0u)\n    {\n        tmp_r = (uint8_t)(base_r + (uint32_t)__builtin_ctz((uint32_t)free_m));\n        buf->scratch_rmask |= UINT64_C(1) << tmp_r;\n    }\n    else\n    {\n        tmp_r = rclass == WF_B2_RC_XMM','    if (rclass == WF_B2_RC_K)\n    {\n        tmp_r = BUSTER_WF_B2_KMASK_BASE; // k0, which holds no value\n    }\n    else if (free_m != 0u)\n    {\n        tmp_r = wf_b2_pick(free_m, width > 16u);\n        buf->scratch_rmask |= UINT64_C(1) << tmp_r;\n    }\n    else\n    {\n        tmp_r = rclass == WF_B2_RC_XMM'),
 ('        sp.width = width < 8u ? 8u : width;','        sp.width = save_w;'),
 ('        rp.width = width < 8u ? 8u : width;','        rp.width = save_w;'),
 ('const uint32_t temp_loc = (uint32_t)BUSTER_WF_B2_PHYS_REG_COUNT + (uint32_t)scratch_slot;','// The saved value of a cycle is in an emergency slot, also for masks: k0 carries the moves from slot to slot, which may be in the same cycle.\n                    const uint32_t temp_loc = (uint32_t)BUSTER_WF_B2_PHYS_REG_COUNT + (copies[reader].width > 16u ? wf_proto.wide_base + wf_proto.wide_count : (uint32_t)scratch_slot);'),
 ('            const uint32_t base_r = rc == WF_B2_RC_XMM ? BUSTER_WF_B2_XMM_BASE\n                                                       : (rc == WF_B2_RC_K ? BUSTER_WF_B2_KMASK_BASE : 0u);\n            const uint16_t amask = rc == WF_B2_RC_XMM ? BUSTER_WF_B2_XMM_ALLOC_MASK\n                                                      : (rc == WF_B2_RC_K ? BUSTER_WF_B2_K_ALLOC_MASK\n                                                                          : BUSTER_WF_B2_GPR_ALLOC_MASK);\n            const uint16_t busy = (uint16_t)((rlive >> base_r) & 0xFFFFu);\n            const uint16_t free_m = (uint16_t)(amask & (uint16_t)(~busy));',
  '            const bool saves_wide = rc == WF_B2_RC_XMM && wf_proto.has_wide;\n            const uint16_t save_s = (uint16_t)(saves_wide ? wf_proto.wide_base + wf_proto.wide_count : scratch_slot);\n            const uint8_t save_w = rc != WF_B2_RC_XMM ? 8u : saves_wide ? 64u : 16u;\n            const uint64_t free_m = wf_b2_class_set(rc, remats[i].width > 16u) & ~rlive;'),
 ('            if (free_m != 0u)\n            {\n                tmp_r = (uint8_t)(base_r + (uint32_t)__builtin_ctz((uint32_t)free_m));','            if (rc == WF_B2_RC_K)\n            {\n                tmp_r = BUSTER_WF_B2_KMASK_BASE;\n            }\n            else if (free_m != 0u)\n            {\n                tmp_r = wf_b2_pick(free_m, remats[i].width > 16u);'),
 ('sp.width = remats[i].width < 8u ? 8u : remats[i].width;','sp.width = save_w;'),
 ('rp.width = remats[i].width < 8u ? 8u : remats[i].width;','rp.width = save_w;'),
 ('sp.disp = wf_b2_slot_disp(scratch_slot, static_alloca_bytes);\n                wf_b2_emit_pmop(buf, sp, wf_b2_cert_move(scratch_slot));','sp.disp = wf_b2_slot_disp(save_s, static_alloca_bytes);\n                wf_b2_emit_pmop(buf, sp, wf_b2_cert_move(save_s));'),
 ('rp.disp = wf_b2_slot_disp(scratch_slot, static_alloca_bytes);\n                wf_b2_emit_pmop(buf, rp, wf_b2_cert_move(scratch_slot));','rp.disp = wf_b2_slot_disp(save_s, static_alloca_bytes);\n                wf_b2_emit_pmop(buf, rp, wf_b2_cert_move(save_s));'),
])
# ---- K-LiveDCE, K-Match, K-RA
b2=[
 ('op == WF_IR_OP_CALL || op == WF_IR_OP_CALL_IND || op == WF_IR_OP_CALL_HELPER','wf_ir_op_has_list(op)',3),
 ('const uint64_t call_m = (uint64_t)_mm512_cmple_epu8_mask(_mm512_sub_epi8(vop, v_call_lo), v_two8);','const uint64_t call_m = (uint64_t)_mm512_cmple_epu8_mask(_mm512_sub_epi8(vop, v_call_lo), v_two8) |\n                                    (uint64_t)_mm512_cmpeq_epi8_mask(vop, _mm512_set1_epi8((char)WF_IR_OP_VEC_SCATTER));'),
 ('static const WfB2SoaMopInfo wf_b2_soa_mop_info[WF_MOP2_OP_COUNT]','static const WfB2SoaMopInfo wf_b2_soa_mop_info[WF_MOP2_OP_SPACE]'),
 ('static const int8_t wf_b2_soa_mop_emit_sp[WF_MOP2_OP_COUNT]','static const int8_t wf_b2_soa_mop_emit_sp[WF_MOP2_OP_SPACE]'),
 ('static const uint8_t wf_b2_soa_mop_scan_tag[WF_MOP2_OP_COUNT]','static const uint8_t wf_b2_soa_mop_scan_tag[WF_MOP2_OP_SPACE]'),
 ('    const uint8_t se_fl = wf_b2_bit_get(ctx->root_bits, i) ? BUSTER_WF_VMOP_F_SIDE_EFFECT : 0u;\n    if (op == WF_IR_OP_ICMP || op == WF_IR_OP_FCMP)\n    {\n        const uint32_t pred','''    const uint8_t se_fl = wf_b2_bit_get(ctx->root_bits, i) ? BUSTER_WF_VMOP_F_SIDE_EFFECT : 0u;
    if (op == WF_IR_OP_VEC_STORE)
    {
        cur_m = wf_b2_soa_push_m(cur_m, WF_MOP2_V_STORE, wf_b2_type_width(sf->ty[sf->op1[i]]), 0u, BUSTER_WF_VMOP_F_SIDE_EFFECT, i, ni,
                                 sf->op0[i], sf->op1[i], sf->op2[i], 0, 0u);
    }
    else if (op == WF_IR_OP_VEC_GATHER || op == WF_IR_OP_VEC_SCATTER)
    {
        // The stream is written backwards: the access, then the record before it, which puts its mask into k7.
        const uint32_t* const list = sf->base_fn->call_args + wf_ir_aux_lo(sf->imm_u64[i]);
        const bool scatters = op == WF_IR_OP_VEC_SCATTER;
        const uint32_t mask = scatters ? list[3] : sf->op2[i];
        cur_m = scatters ? wf_b2_soa_push_m(cur_m, WF_MOP2_V_SCATTER, wf_b2_type_width(sf->ty[list[2]]), 0u, BUSTER_WF_VMOP_F_SIDE_EFFECT, i, ni,
                                            list[0], list[1], list[2], 0, 0u)
                         : wf_b2_soa_push_m(cur_m, WF_MOP2_V_GATHER, w, 0u, 0u, i, vd, sf->op0[i], sf->op1[i], ni, 0, 0u);
        cur_m = wf_b2_soa_push_m(cur_m, WF_MOP2_V_MASK, wf_b2_type_width(sf->ty[mask]), 0u, BUSTER_WF_VMOP_F_SIDE_EFFECT, i, ni, mask, ni, ni, 0, 0u);
        wf_proto.k_alloc = BUSTER_WF_B2_K_ALLOC_MASK & 0x7Fu;
    }
    else if (op == WF_IR_OP_ICMP || op == WF_IR_OP_FCMP)
    {
        const uint32_t pred'''),
 ('        ctx->has_wide = wf_b2_soa_any_wide(sf);\n','        ctx->has_wide = wf_b2_soa_any_wide(sf);\n        wf_proto = (WfB2Proto){ .k_alloc = BUSTER_WF_B2_K_ALLOC_MASK & 0x7Eu };\n        for (uint32_t i = 0u; i < ni; i += 1u)\n        {\n            wf_proto.has_wide |= sf->ty[i] == WF_IR_TY_V256 || sf->ty[i] == WF_IR_TY_V512;\n        }\n'),
]
p=R+'b2_soa.c'; t=open(p).read()
for a,b,*n in b2:
    want=n[0] if n else 1; assert t.count(a)==want,(t.count(a),want,a[:80]); t=t.replace(a,b)
# the allocator of the three other banks
i=t.index('typedef struct WfB2SoaNonGprState WfB2SoaNonGprState;'); j=t.index('// Outlined 16-lane in-register ZMM spill-slot coloring')
t=t[:i]+'''typedef struct WfB2SoaNonGprState WfB2SoaNonGprState;
struct WfB2SoaNonGprState
{
    __m512i end[3]; // zmm0-15, zmm16-31, k0-k7
    uint32_t val[3][16];
    uint16_t busy[3];
    uint16_t ever[3];
    bool inited;
};

// PROTO: one routine for the vector and mask banks: expiry, a tie, a preference, the first free register, or the cheapest one.
static BUSTER_B2_COLD_PMOST void wf_b2_soa_alloc_non_gpr(const WfOptSoAFunc* sf, const WfB2SoaCtx* ctx,
                                                         const WfOptB2FuncOut* out, WfB2SoaRaState* rs,
                                                         WfB2SoaNonGprState* st, uint8_t rc, uint32_t v, uint32_t s,
                                                         uint32_t e, uint8_t hz, uint8_t pref, uint8_t tied,
                                                         bool is_rm, uint8_t* val_reg, uint32_t* spilled_v,
                                                         uint32_t* spilled_cnt)
{
    if (!st->inited)
    {
        memset(st, 0, sizeof(*st));
        st->inited = true;
    }
    uint32_t bank = 3u;
    uint32_t lane = 0u;
    if ((hz & 1u) == 0u)
    {
        const bool wide = wf_b2_type_width(sf->ty[v]) > 16u;
        const uint64_t set = wf_b2_class_set(rc, wide);
        const uint16_t allowed[3] = { (uint16_t)(set >> 16), (uint16_t)(set >> 32), (uint16_t)(set >> 48) };
        const __m512i vs = _mm512_set1_epi32((int)s);
        uint16_t free_m[3];
        for (uint32_t b = 0u; b < 3u; b += 1u)
        {
            st->busy[b] &= (uint16_t)~_mm512_cmplt_epu32_mask(st->end[b], vs);
            free_m[b] = (uint16_t)(allowed[b] & ~st->busy[b]);
        }
        const uint32_t pb = (uint32_t)(pref >> 4) - 1u;
        const uint32_t tb = (uint32_t)(tied >> 4) - 1u;
        if (tied != BUSTER_WF_B2_REG_NONE && ((allowed[tb] >> (tied & 15u)) & 1u) != 0u)
        {
            bank = tb;
            lane = tied & 15u;
        }
        else if (pb < 3u && ((free_m[pb] >> (pref & 15u)) & 1u) != 0u)
        {
            bank = pb;
            lane = pref & 15u;
        }
        else if ((free_m[0] | free_m[1] | free_m[2]) != 0u)
        {
            bank = wide && free_m[1] != 0u ? 1u : free_m[0] != 0u ? 0u : free_m[1] != 0u ? 1u : 2u;
            lane = (uint32_t)__builtin_ctz(free_m[bank]);
        }
        else
        {
            if (!rs->weights_ready)
            {
                wf_b2_soa_ra_ensure_weights(sf, ctx, out, rs);
            }
            const uint32_t wv = is_rm ? 0u : (rs->val_weight[v] + 1u);
            uint32_t best_w = UINT32_MAX;
            uint32_t best_e = 0u;
            uint32_t victim_b = 3u;
            uint32_t victim_l = 0u;
            for (uint32_t b = 0u; b < 3u; b += 1u)
            {
                uint32_t ends[16] __attribute__((aligned(64)));
                _mm512_store_si512((void*)ends, st->end[b]);
                for (uint32_t m = allowed[b]; m != 0u; m &= m - 1u)
                {
                    const uint32_t l = (uint32_t)__builtin_ctz(m);
                    const uint32_t ov = st->val[b][l];
                    const uint32_t w = wf_b2_soa_is_remat(sf, ov) ? 0u : (rs->val_weight[ov] + 1u);
                    if (w < best_w || (w == best_w && ends[l] > best_e))
                    {
                        best_w = w;
                        best_e = ends[l];
                        victim_b = b;
                        victim_l = l;
                    }
                }
            }
            if (wv > best_w || (wv == best_w && e < best_e))
            {
                const uint32_t ov = st->val[victim_b][victim_l];
                val_reg[ov] = BUSTER_WF_B2_REG_NONE;
                if (!wf_b2_soa_is_remat(sf, ov))
                {
                    spilled_v[*spilled_cnt] = ov;
                    *spilled_cnt += 1u;
                }
                bank = victim_b;
                lane = victim_l;
            }
        }
    }
    if (bank < 3u)
    {
        const __mmask16 lm = (__mmask16)(1u << lane);
        st->busy[bank] |= (uint16_t)lm;
        st->ever[bank] |= (uint16_t)lm;
        st->end[bank] = _mm512_mask_set1_epi32(st->end[bank], lm, (int)e);
        st->val[bank][lane] = v;
        val_reg[v] = (uint8_t)((bank + 1u) * 16u + lane);
    }
    else if (!is_rm)
    {
        spilled_v[*spilled_cnt] = v;
        *spilled_cnt += 1u;
    }
}

'''+t[j:]
def sub(a,b,n=1):
    global t
    assert t.count(a)==n,(t.count(a),n,a[:100]); t=t.replace(a,b)
sub('(non_gpr.inited ? (((uint64_t)non_gpr.ever_xmm << 16) | ((uint64_t)non_gpr.ever_k << 32))','(non_gpr.inited ? (((uint64_t)non_gpr.ever[0] << 16) | ((uint64_t)non_gpr.ever[1] << 32) | ((uint64_t)non_gpr.ever[2] << 48))')
# two sizes of slots
sub('''        *out_spill_slots = wf_b2_soa_color_spills(arena, rs->lpos, np, spilled_v, spilled_cnt, val_start, rs->val_end,
                                                  rs->val_weight, rs->val_slot, ctx->unshared_slots);
''','''        uint32_t* const wide_v = (uint32_t*)wf_b2_soa_alloc(arena, (size_t)(spilled_cnt + 1u) * 2u * sizeof(uint32_t));
        uint32_t* const slim_v = wide_v + spilled_cnt + 1u;
        uint32_t nw = 0u;
        uint32_t nn = 0u;
        for (uint32_t k = 0u; k < spilled_cnt; k += 1u)
        {
            const bool wide = wf_b2_type_width(sf->ty[spilled_v[k]]) > 16u;
            wide_v[nw] = spilled_v[k];
            slim_v[nn] = spilled_v[k];
            nw += wide ? 1u : 0u;
            nn += wide ? 0u : 1u;
        }
        *out_spill_slots = nn == 0u ? 0u : wf_b2_soa_color_spills(arena, rs->lpos, np, slim_v, nn, val_start, rs->val_end,
                                                  rs->val_weight, rs->val_slot, ctx->unshared_slots);
        wf_proto.wide_base = *out_spill_slots + 2u + BUSTER_WF_B2_BORROWED;
        if (nw != 0u)
        {
            wf_proto.wide_count = wf_b2_soa_color_spills(arena, rs->lpos, np, wide_v, nw, val_start, rs->val_end, rs->val_weight, rs->val_slot,
                                                         ctx->unshared_slots);
            for (uint32_t k = 0u; k < nw; k += 1u)
            {
                rs->val_slot[wide_v[k]] = (uint16_t)(rs->val_slot[wide_v[k]] + wf_proto.wide_base);
            }
        }
''')
i=t.index('// The registers that one operation may borrow when'); j=t.index('typedef struct WfB2SoaScratchState WfB2SoaScratchState;'); k=t.index('// Outlined 16-lane in-register ZMM spill-slot coloring')
block=t[i:j]; t=t[:i]+t[j:]; t=t.replace('// Outlined 16-lane in-register ZMM spill-slot coloring',block+'// Outlined 16-lane in-register ZMM spill-slot coloring',1)
sub('            out->spill_slot_count = spill_slots;\n','            out->spill_slot_count = spill_slots;\n            wf_proto.wide_base = spilled_cnt == 0u ? 2u + BUSTER_WF_B2_BORROWED : wf_proto.wide_base;\n            out->wide_base = wf_proto.wide_base;\n            out->wide_slot_count = wf_proto.wide_count;\n')
sub('                ok = emit_ok && edges_ok;\n','                ok = emit_ok && edges_ok;\n                out->wide_frame_slots = !wf_proto.has_wide ? 0u : wf_proto.wide_count + (wf_proto.wide_borrowed > 2u ? wf_proto.wide_borrowed : 2u);\n')
sub('(uint32_t)BUSTER_WF_B2_PHYS_REG_COUNT + (uint32_t)spill_slots + 2u,','(uint32_t)BUSTER_WF_B2_PHYS_REG_COUNT + wf_proto.wide_base + wf_proto.wide_count + 2u,')
# borrowing
sub('    uint8_t saved_reg[BUSTER_WF_B2_BORROWED];\n','    uint8_t saved_reg[BUSTER_WF_B2_BORROWED];\n    uint8_t saved_width[BUSTER_WF_B2_BORROWED];\n    uint16_t saved_slot[BUSTER_WF_B2_BORROWED];\n    uint32_t saved_wide;\n')
sub('        ss.saved_cnt = 0u;\n','        ss.saved_cnt = 0u;\n        ss.saved_wide = 0u;\n')
i=t.index('// Cold scratch-register spill fallback (only when ALL 14'); j=t.index('// Cold IDIV/UDIV/IREM/UREM emitter')
t=t[:i]+'''// PROTO: borrows a register of SET that no operand has, and saves all that it may hold: 8 bytes of a general or mask register,
// 16 of a vector one, or 64 in a function with wide values.
static BUSTER_B2_COLD uint8_t wf_b2_soa_emit_save_scratch(WfB2SoaEmitCtx* ec, uint64_t set, bool wide, uint64_t pinned, WfB2SoaScratchState* ss)
{
    const uint8_t tr = wf_b2_pick(set & ~pinned, wide);
    if (ss->saved_cnt < BUSTER_WF_B2_BORROWED)
    {
        const bool vector = wf_b2_reg_rclass(tr) == WF_B2_RC_XMM;
        const uint8_t width = !vector ? 8u : wf_proto.has_wide ? 64u : 16u;
        const uint16_t slot = (uint16_t)(width == 64u ? wf_proto.wide_base + wf_proto.wide_count + ss->saved_wide
                                                      : (uint32_t)ec->save_slot + ss->saved_cnt);
        ss->saved_reg[ss->saved_cnt] = tr;
        ss->saved_width[ss->saved_cnt] = width;
        ss->saved_slot[ss->saved_cnt] = slot;
        ss->saved_cnt += 1u;
        ss->saved_wide += width == 64u ? 1u : 0u;
        wf_proto.wide_borrowed = ss->saved_wide > wf_proto.wide_borrowed ? ss->saved_wide : wf_proto.wide_borrowed;
        ec->mbuf->borrowed = ss->saved_cnt > ec->mbuf->borrowed ? ss->saved_cnt : ec->mbuf->borrowed;
        wf_b2_soa_emit_spill_store(ec, width, tr, slot);
    }
    else
    {
        ec->mbuf->oom = true;
    }
    return tr;
}

static BUSTER_B2_COLD void wf_b2_soa_emit_restore_scratch(WfB2SoaEmitCtx* ec, const WfB2SoaScratchState* ss)
{
    BUSTER_B2_NOVEC
    for (uint32_t k = ss->saved_cnt; k > 0u; k -= 1u)
    {
        WfOptPhysMop rp = { WF_MOP2_RELOAD_LOAD,
                            ss->saved_width[k - 1u],
                            0u,
                            (uint8_t)(BUSTER_WF_PMOP_F_HAS_MEM | BUSTER_WF_PMOP_F_MEM_FRAME |
                                      BUSTER_WF_PMOP_F_RELOAD_LOAD),
                            ss->saved_reg[k - 1u],
                            BUSTER_WF_B2_REG_NONE,
                            BUSTER_WF_B2_REG_NONE,
                            BUSTER_WF_B2_REG_NONE,
                            wf_b2_slot_disp(ss->saved_slot[k - 1u], ec->ctx->static_alloca_bytes),
                            0 };
        wf_b2_emit_pmop(ec->mbuf, rp, wf_b2_cert_move(ss->saved_slot[k - 1u]));
    }
}

static BUSTER_B2_COLD uint8_t wf_b2_soa_emit_pick_scratch_cold(WfB2SoaEmitCtx* ec, uint32_t j, uint32_t pos, uint64_t set, bool wide,
                                                               uint64_t pinned, WfB2SoaScratchState* ss)
{
    if (!ss->synced_now)
    {
        wf_b2_soa_emit_sync_rmask(ec, j);
        ss->synced_now = true;
    }
    uint64_t fm = set & ~(ec->live_rmask | pinned);
    if (fm == 0u && !ss->expired_now)
    {
        const __m512i vpos = _mm512_set1_epi32((int)pos);
        uint64_t live = 0u;
        for (uint32_t b = 0u; b < 4u; b += 1u)
        {
            live |= (uint64_t)_mm512_cmpge_epu32_mask(_mm512_loadu_si512((const void*)(ec->reg_end_pos + 16u * b)), vpos) << (16u * b);
        }
        ec->live_rmask &= live;
        ss->expired_now = true;
        fm = set & ~(ec->live_rmask | pinned);
    }
    const uint8_t tr = fm != 0u ? wf_b2_pick(fm, wide) : wf_b2_soa_emit_save_scratch(ec, set, wide, pinned, ss);
    // This one may be a callee-saved register that no value was allocated to (#5834).
    ec->mbuf->scratch_rmask |= UINT64_C(1) << tr;
    return tr;
}

// RC has bit 7 set for a value of more than 16 bytes.
static inline uint8_t wf_b2_soa_emit_pick_scratch(WfB2SoaEmitCtx* ec, uint32_t j, uint32_t pos, uint8_t rc,
                                                  uint64_t pinned, WfB2SoaScratchState* ss)
{
    const bool wide = (rc & 0x80u) != 0u;
    const uint64_t set = wf_b2_class_set(rc & 0x7Fu, wide);
    const uint64_t first = (rc & 0x7Fu) == WF_B2_RC_GPR ? (uint64_t)BUSTER_WF_B2_GPR_CALLER_MASK : set;
    const uint64_t free_ever = first & ~(ec->ever_used_rmask | pinned);
    return BUSTER_LIKELY(free_ever != 0u) ? wf_b2_pick(free_ever, wide) : wf_b2_soa_emit_pick_scratch_cold(ec, j, pos, set, wide, pinned, ss);
}

static inline uint8_t wf_b2_soa_scratch_class(uint8_t ty)
{
    return (uint8_t)(wf_b2_type_rclass(ty) | (wf_b2_type_width(ty) > 16u ? 0x80u : 0u));
}

'''+t[j:]
sub('wf_b2_soa_emit_pick_scratch(ec, j, pos, wf_b2_type_rclass(sf->ty[sv]), pinned, &ss)','wf_b2_soa_emit_pick_scratch(ec, j, pos, wf_b2_soa_scratch_class(sf->ty[sv]), pinned, &ss)')
sub('wf_b2_soa_emit_pick_scratch(ec, j, pos, wf_b2_type_rclass(sf->ty[c_vd]), pinned, &ss)','wf_b2_soa_emit_pick_scratch(ec, j, pos, wf_b2_soa_scratch_class(sf->ty[c_vd]), pinned, &ss)')
sub('uint32_t reg_end_pos[BUSTER_WF_B2_PHYS_REG_COUNT] __attribute__((aligned(64)));','uint32_t reg_end_pos[64] __attribute__((aligned(64)));',2)
sub('memset(reg_end_pos, 0, (size_t)BUSTER_WF_B2_PHYS_REG_COUNT * sizeof(uint32_t));','memset(reg_end_pos, 0, 64u * sizeof(uint32_t));')
sub('    if (m->op == WF_MOP2_ARG_MOV)\n    {\n        wf_b2_soa_emit_arg','    if (m->op == WF_MOP2_ARG_MOV || m->op == WF_MOP2_V_MASK)\n    {\n        wf_b2_soa_emit_arg')
sub('    WfOptPhysMop pm = { WF_MOP2_ARG_MOV, m->width, m->cc_scale,','    WfOptPhysMop pm = { m->op, m->width, m->cc_scale,')
open(p,'w').write(t)
# ---- the checker, with its own rules
edit('b2_verify.c',[
 ('static bool wf_b2v_is_call(uint8_t op)\n{\n    return op == WF_IR_OP_CALL || op == WF_IR_OP_CALL_IND || op == WF_IR_OP_CALL_HELPER;','static bool wf_b2v_is_call(uint8_t op)\n{\n    return op == WF_IR_OP_CALL || op == WF_IR_OP_CALL_IND || op == WF_IR_OP_CALL_HELPER || op == WF_IR_OP_VEC_SCATTER;'),
 ('op == WF_IR_OP_X86_SYS || wf_b2v_is_volatile_load(ins);','op == WF_IR_OP_X86_SYS || op == WF_IR_OP_VEC_STORE || op == WF_IR_OP_VEC_SCATTER || wf_b2v_is_volatile_load(ins);'),
 ('    else if (n != 1u)\n    {\n        ok = false;\n    }\n    else if (wf_b2v_is_remat(fn, i))','''    else if (op == WF_IR_OP_VEC_STORE)
    {
        ok = n == 1u && wf_b2v_same(c, m, wf_b2v_want(WF_MOP2_V_STORE, wf_b2_type_width(fn->insts[ins->op1].ty), none, ins->op0, ins->op1, ins->op2));
    }
    else if (op == WF_IR_OP_VEC_GATHER || op == WF_IR_OP_VEC_SCATTER)
    {
        const uint32_t* const list = fn->call_args + wf_ir_aux_lo(imm);
        const bool scatters = op == WF_IR_OP_VEC_SCATTER;
        const uint32_t mask = scatters ? list[3] : ins->op2;
        ok = n == 2u && wf_b2v_same(c, m, wf_b2v_want(WF_MOP2_V_MASK, wf_b2_type_width(fn->insts[mask].ty), none, mask, none, none)) &&
             wf_b2v_same(c, last, scatters ? wf_b2v_want(WF_MOP2_V_SCATTER, wf_b2_type_width(fn->insts[list[2]].ty), none, list[0], list[1], list[2])
                                           : wf_b2v_want(WF_MOP2_V_GATHER, w, i, ins->op0, ins->op1, none));
    }
    else if (n != 1u)
    {
        ok = false;
    }
    else if (wf_b2v_is_remat(fn, i))'''),
 ('    return -(int32_t)(objects + (s + 1u) * BUSTER_WF_B2V_SLOT_BYTES);','    return s >= c->out->wide_base ? (int32_t)((s - c->out->wide_base) * 64u) : -(int32_t)(objects + (s + 1u) * BUSTER_WF_B2V_SLOT_BYTES);'),
 ('    return wf_b2v_allocatable(r) && v < c->fn->inst_count && wf_b2_reg_rclass(r) == wf_b2_type_rclass(c->fn->insts[v].ty);','    const bool high = r >= BUSTER_WF_B2_HIGH_BASE && r < BUSTER_WF_B2_KMASK_BASE; // only wide values\' operations can name these\n    return (wf_b2v_allocatable(r) || r == BUSTER_WF_B2_KMASK_BASE) && v < c->fn->inst_count && wf_b2_reg_rclass(r) == wf_b2_type_rclass(c->fn->insts[v].ty) &&\n           (!high || wf_b2_type_width(c->fn->insts[v].ty) > 16u);'),
 ('            !wf_b2v_allocatable(pm->dst_reg) || !wf_b2v_allocatable(pm->src0_reg) ||','            !(wf_b2v_allocatable(pm->dst_reg) || (edge != 0u && pm->dst_reg == BUSTER_WF_B2_KMASK_BASE)) ||\n            !(wf_b2v_allocatable(pm->src0_reg) || (edge != 0u && pm->src0_reg == BUSTER_WF_B2_KMASK_BASE)) ||'),
 ('|| other != none || !wf_b2v_allocatable(r) ||\n            slot >= st->slots || pm->width == 0u || pm->width > BUSTER_WF_B2V_SLOT_BYTES)','|| other != none || !(wf_b2v_allocatable(r) || (edge != 0u && r == BUSTER_WF_B2_KMASK_BASE)) ||\n            slot >= st->slots || pm->width == 0u || pm->width > (slot >= c->out->wide_base ? 64u : BUSTER_WF_B2V_SLOT_BYTES))'),
 ('    const bool moved = m->op == WF_MOP2_ARG_MOV && pm->src0_reg == BUSTER_WF_B2_REG_NONE;','    const bool moved = (m->op == WF_MOP2_ARG_MOV || m->op == WF_MOP2_V_MASK) && pm->src0_reg == BUSTER_WF_B2_REG_NONE;\n    const bool uses_k7 = m->op == WF_MOP2_V_GATHER || m->op == WF_MOP2_V_SCATTER;'),
 ('(in_slot && el->slot >= out->spill_slot_count))','(in_slot && el->slot >= out->spill_slot_count && !(el->slot >= out->wide_base && el->slot < out->wide_base + out->wide_slot_count)))'),
 ('    const uint32_t slots = in_frame > least ? in_frame : least;','    const uint32_t slim = in_frame > least ? in_frame : least;\n    const uint32_t slots = out->wide_base + out->wide_frame_slots > slim ? out->wide_base + out->wide_frame_slots : slim;'),
 ('(int64_t)out->frame_bytes < -(int64_t)wf_b2v_slot_disp(c, slots - 1u))','(int64_t)out->frame_bytes < -(int64_t)wf_b2v_slot_disp(c, slim - 1u) || slim > out->wide_base)'),
])
p=R+'b2_verify.c'; t=open(p).read()
i=t.index('static const char* wf_b2v_step_selected('); j=t.index('    return bad;\n}',i)
t=t[:j]+'''    // The mask of a gather or scatter is in k7 when it runs, by the record before it, and k7 is empty afterwards.
    if (bad == NULL && m->op == WF_MOP2_V_MASK)
    {
        wf_b2v_write(st, BUSTER_WF_B2_K7, vals[0]);
    }
    else if (bad == NULL && uses_k7)
    {
        bad = st->reg[BUSTER_WF_B2_K7] != wf_b2v_val(c, m[-1].v_src0) ? "gather or scatter whose mask is not in k7"
              : m->op == WF_MOP2_V_GATHER && pm->dst_reg == pm->src1_reg ? "gather into the register of its index"
                                                                         : NULL;
        st->reg[BUSTER_WF_B2_K7] = none;
    }
'''+t[j:]
open(p,'w').write(t)
print('patched')
# k0 only ever as the scratch of an edge's moves
edit('b2_verify.c',[
 ('    return (wf_b2v_allocatable(r) || r == BUSTER_WF_B2_KMASK_BASE) && v < c->fn->inst_count','    return wf_b2v_allocatable(r) && v < c->fn->inst_count'),
 ('                (!wf_b2v_fits_reg(c, r, v) || pm->width < wf_b2_type_width(c->fn->insts[v].ty)))','                (!(wf_b2v_fits_reg(c, r, v) || (edge != 0u && r == BUSTER_WF_B2_KMASK_BASE && wf_b2_type_rclass(c->fn->insts[v].ty) == WF_B2_RC_K)) ||\n                 pm->width < wf_b2_type_width(c->fn->insts[v].ty)))'),
 ('            pm->idx_reg != none || !wf_b2v_fits_reg(c, pm->dst_reg, pc->val) ||','            pm->idx_reg != none ||\n            !(wf_b2v_fits_reg(c, pm->dst_reg, pc->val) || (edge != 0u && pm->dst_reg == BUSTER_WF_B2_KMASK_BASE && wf_b2_type_rclass(c->fn->insts[pc->val].ty) == WF_B2_RC_K)) ||'),
])
print('checker: k0 on edges only')
# "has a list" and "is a call" are two questions in the checker
edit('b2_verify.c',[
 (' || op == WF_IR_OP_CALL_HELPER || op == WF_IR_OP_VEC_SCATTER;',' || op == WF_IR_OP_CALL_HELPER;'),
 ('    else if (wf_b2v_is_call(op))\n    {\n        const uint32_t target','    else if (wf_ir_op_has_list(op))\n    {\n        const uint32_t target'),
 ('        wf_b2v_write(st, BUSTER_WF_B2_K7, vals[0]);','        wf_b2v_write(st, BUSTER_WF_B2_K7, wf_b2v_val(c, m->v_src0));'),
])
# two operations that use several masks at once
edit('ir.h',[
 ('WF_IR_TR_B2_ROOT | WF_IR_TR_B2_SPECIAL_USES | WF_IR_TR_LIST)\n\n','''WF_IR_TR_B2_ROOT | WF_IR_TR_B2_SPECIAL_USES | WF_IR_TR_LIST) \\
    BUSTER_WF_IR_OP(VEC_CMP, "vec.cmp", 3u, WF_IR_RT_INT_MASK, BUSTER_WF_IR_OT3(WF_IR_OT_VEC, WF_IR_OT_SAME_OP0, WF_IR_OT_MASK_OR_I64), WF_IR_TR_REMAP_OP0 | WF_IR_TR_REMAP_OP12 | WF_IR_TR_PURE | WF_IR_TR_PLAIN_TEXT) \\
    BUSTER_WF_IR_OP(VEC_KAND, "vec.kand", 2u, WF_IR_RT_INT_MASK, BUSTER_WF_IR_OT2(WF_IR_OT_SAME_RESULT, WF_IR_OT_SAME_RESULT), WF_IR_TR_REMAP_OP0 | WF_IR_TR_REMAP_OP12 | WF_IR_TR_PURE | WF_IR_TR_PLAIN_TEXT)\n\n'''),
 ('WF_IR_OP_COUNT == 90,','WF_IR_OP_COUNT == 92,'),
])
edit('b2_layout.h',[('    WF_MOP2_OP_SPACE = 256,\n','    WF_MOP2_V_CMP = 196,     // dst{src2} = src0 < src1, signed 32-bit lanes; the rest of dst is 0\n    WF_MOP2_V_KAND = 197,    // dst = src0 & src1\n    WF_MOP2_OP_SPACE = 256,\n')])
edit('b2_soa.c',[('    else if (op == WF_IR_OP_VEC_GATHER || op == WF_IR_OP_VEC_SCATTER)\n    {\n        // The stream','''    else if (op == WF_IR_OP_VEC_CMP)
    {
        cur_m = wf_b2_soa_push_m(cur_m, WF_MOP2_V_CMP, w, 0u, 0u, i, vd, sf->op0[i], sf->op1[i], sf->op2[i], 0, 0u);
    }
    else if (op == WF_IR_OP_VEC_KAND)
    {
        cur_m = wf_b2_soa_push_m(cur_m, WF_MOP2_V_KAND, w, 0u, 0u, i, vd, sf->op0[i], sf->op1[i], ni, 0, 0u);
    }
    else if (op == WF_IR_OP_VEC_GATHER || op == WF_IR_OP_VEC_SCATTER)
    {
        // The stream''')])
edit('b2_verify.c',[('    [WF_IR_OP_VEC_BIN] = { WF_MOP2_VEC, 2u, 1u, 0u },\n','    [WF_IR_OP_VEC_BIN] = { WF_MOP2_VEC, 2u, 1u, 0u },\n    [WF_IR_OP_VEC_CMP] = { WF_MOP2_V_CMP, 3u, 0u, 0u },\n    [WF_IR_OP_VEC_KAND] = { WF_MOP2_V_KAND, 2u, 0u, 0u },\n')])
