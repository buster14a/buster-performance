// Function bodies lowered by the shape of their next tokens (#5822). Included by c_wavefront_lower.c after the statement loop it replaces.
//
// wf_shape_make gives each body token one byte: what it is together with the tokens after it (a leaf and the token behind it, a closing
// parenthesis and its successor, a statement start). A handler lowers all tokens of its shape and ends in its own jump on the next shape.
// Handlers are functions that tail-call each other, with the state of the expression in registers. What ends an expression depends on
// where it stands: each context (statement, condition, return) has its own pair of tables, for the operand and the operator position.
//
// Everything the hot paths do not take goes to the cold helpers of wf_eval_expr through eng->expr_io, in the order it uses.

#define WFS_CC __attribute__((preserve_none))
#ifndef WFS_ALIGN
#define WFS_ALIGN 16
#endif
#define WFS_HOT __attribute__((preserve_none, noinline, minsize, aligned(WFS_ALIGN), section(".text.wf_hot_shape")))
#define WFS_COLD __attribute__((preserve_none, noinline, minsize, section(".text.unlikely.")))
#define WFS_INL static inline __attribute__((always_inline, preserve_none))

// The token behind a leaf, or a token in the operator position. A closing parenthesis is joined with its successor.
enum
{
    WFS_F_OTHER,
    WFS_F_SEMI,
    WFS_F_COMMA,
    WFS_F_RP,
    WFS_F_RB,
    WFS_F_BIN,
    WFS_F_ASG,
    WFS_F_OPASG,
    WFS_F_LOG,
    WFS_F_CALL,
    WFS_F_IDX,
    WFS_F_RPSEMI,
    WFS_F_RPLK,
    WFS_F_RPRP,
    WFS_F_RPBIN,
    WFS_F_RPPOST,
    // before joining
    WFS_R_MEMB = 11,
    WFS_R_INCDEC = 12,
    WFS_R_LK = 13,
};

enum
{
    WFS_ID = 0,       // + follow
    WFS_INT = 16,     // + follow
    WFS_MEM = 32,     // name, `->` or `.`, name; + follow
    WFS_SET_INT = 48, // `x = 1 ;`
    WFS_SET_ID = 49,  // `x = y ;`
    WFS_MEMB = 64,    // `->` or `.`, name; + follow
    WFS_IF = 80,
    WFS_WHILE,
    WFS_RET,
    WFS_RET_SEMI,
    WFS_RET_LEAF,
    WFS_DECL,
    WFS_LK,
    WFS_RK,
    WFS_RK_ELSE,
    WFS_RARE,
    WFS_NOT,
    WFS_INCDEC,
    WFS_EXT,
    WFS_OTHER,
    WFS_LP_TY,
    WFS_LP_ID,
    WFS_PUNCT = 96, // + follow
    WFS_LP = 112,
    WFS_INFIX = 113, // `?` and `:`
    WFS_COUNT = 128,
};

static uint8_t wf_shape[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD + 64u] __attribute__((aligned(64)));

typedef struct WfsTab WfsTab;
#define WFS_ARGS uint32_t p, WfEngine *eng, uint32_t d, uint32_t otop, uint32_t vsp, uint32_t mc, WfVal v, const WfsTab *tab, uint32_t x
#define WFS_PASS p, eng, d, otop, vsp, mc, v, tab, x
typedef WfExprOut(WFS_CC* WfsFn)(WFS_ARGS);
struct WfsTab
{
    WfsFn opd[WFS_COUNT];
    WfsFn opr[WFS_COUNT];
};
#define WFS_TAIL(f) __attribute__((musttail)) return (f)(WFS_PASS)
#define WFS_OPD() WFS_TAIL(tab->opd[wf_shape[p]])
#define WFS_OPR() WFS_TAIL(tab->opr[wf_shape[p]])
#define WFS_UNUSED() (void)p, (void)eng, (void)d, (void)otop, (void)vsp, (void)mc, (void)v, (void)tab, (void)x

static const WfsTab wfs_stmt_tab, wfs_cond_tab, wfs_ret_tab, wfs_c_tab;
static const WfsFn wfs_stmt[WFS_COUNT];

// State of the statement level, which an expression does not touch.
static uint32_t wfs_ctrl;     // (control stack height << 8) | brace depth that closes its top
static uint32_t wfs_body_end;
static uint32_t wfs_lbl_head;
static uint32_t wfs_lbl_end;
static uint32_t wfs_is_while;
static uint32_t wfs_prev_cfl;

#define WFS_ASSIGN_OP (BUSTER_WF_OPR(WF_TOK_ASSIGN, 2u) & ~UINT32_C(0x8000))

WFS_COLD static WfExprOut wfs_done(WFS_ARGS)
{
    WFS_UNUSED();
    eng->mop_count = mc;
    return (WfExprOut){ .v = 0u, .next_p = p, .cc = 0u };
}

WFS_COLD static WfExprOut wfs_stmt_flush(WFS_ARGS);

// To the next statement at p, with the state an expression statement starts from.
WFS_INL WfExprOut wfs_next(WFS_ARGS)
{
    if (BUSTER_UNLIKELY(p >= wfs_body_end))
    {
        WFS_TAIL(wfs_done);
    }
    if (BUSTER_UNLIKELY(mc >= BUSTER_WF_MOP_RING_CAP - 256u))
    {
        WFS_TAIL(wfs_stmt_flush);
    }
    d = 0x40u;
    otop = 0u;
    vsp = 0u;
    tab = &wfs_stmt_tab;
    v = BUSTER_WF_VAL_IMM | (2u << 8);
    WFS_TAIL(wfs_stmt[wf_shape[p]]);
}

WFS_COLD static WfExprOut wfs_stmt_flush(WFS_ARGS)
{
    eng->mop_count = mc;
    wf_flush_mops_cold(eng);
    mc = eng->mop_count;
    WFS_TAIL(wfs_next);
}

// After a statement that may be the only one of an unbraced if, else or loop.
WFS_COLD static WfExprOut wfs_single_cold(WFS_ARGS)
{
    eng->mop_count = mc;
    const uint64_t cr = wf_close_single_stmt_ctrl_cold(eng, p, wfs_body_end, wfs_ctrl >> 8);
    p = (uint32_t)cr;
    wfs_ctrl = (uint32_t)(cr >> 32);
    mc = eng->mop_count;
    WFS_TAIL(wfs_next);
}

WFS_HOT static WfExprOut wfs_single(WFS_ARGS)
{
    uint32_t csp = wfs_ctrl >> 8;
    const WfCtrlFrame* const top = &eng->ctrl[csp - 1u];
    if (BUSTER_LIKELY((top->kind == 1u || top->kind == 2u) && (top->kind == 2u || eng->tok_kind[p] != WF_TOK_KW_ELSE) &&
                      top->undo_mark == eng->undo_count))
    {
        wf_store_mop32(eng, mc, WF_MOP_LABEL | (BUSTER_WF_MOP_FLAG_LABEL << 20), top->lbl_end);
        mc += 1u;
        csp -= 1u;
        const uint32_t nbd = (uint32_t)eng->ctrl[csp - 1u].target_bdepth;
        wfs_ctrl = (csp << 8) | nbd;
        if (BUSTER_UNLIKELY(nbd == 255u))
        {
            WFS_TAIL(wfs_single_cold);
        }
        WFS_TAIL(wfs_next);
    }
    WFS_TAIL(wfs_single_cold);
}

WFS_INL WfExprOut wfs_after_stmt(WFS_ARGS)
{
    if ((uint8_t)wfs_ctrl == 255u)
    {
        WFS_TAIL(wfs_single);
    }
    WFS_TAIL(wfs_next);
}

// One reduction of the pending operator: wf_eval_expr's, on this state. push_op is the operator that asks for it, 0 at an end.
// False when the operator has no left operand.
static inline __attribute__((always_inline)) bool wfs_reduce(
    WfEngine* eng, uint32_t* pd, uint32_t* potop, uint32_t* pvsp, uint32_t* pmc, WfVal* pv, const uint32_t push_op)
{
    uint32_t d_osp = *pd;
    uint32_t otop = *potop;
    uint32_t vsp = *pvsp;
    uint32_t mc = *pmc;
    WfVal vtop = *pv;
    const uint32_t sb = eng->expr_stk_top;
    bool ok = true;
    const uint32_t op_packed = otop;
    if ((d_osp & 0x3fu) != 0u)
    {
        d_osp -= 1u;
        otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];
    }
    else
    {
        otop = 0u;
    }
    if (BUSTER_LIKELY((op_packed & 0x180u) == 0u))
    {
        if (BUSTER_UNLIKELY(vsp == 0u))
        {
            ok = false;
        }
        else
        {
            vsp -= 1u;
            const WfVal lv = eng->expr_vstk[sb + vsp];
            const WfVal rv = vtop;
            const uint8_t target_reg = ((push_op | otop) == 0u) ? (uint8_t)((d_osp >> 8) & 15u) : wf_sreg[((d_osp >> 16) & 7u) + vsp];
            const uint32_t lv_lo = (uint32_t)lv;
            const uint32_t rv_lo = (uint32_t)rv;
            const uint32_t lv_ty = lv_lo >> 8;
            const uint32_t rv_ty = rv_lo >> 8;
            const uint8_t tok = (uint8_t)((op_packed >> 9) & 0x3fu);
            bool reduced = false;
            if (tok == WF_TOK_ASSIGN)
            {
                const uint32_t lm = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
                const uint32_t rm = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
                const uint32_t lsz = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (lv_ty & 3u);
                const uint32_t rsz = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (rv_ty & 3u);
                const uint32_t r_imm_i32 = (uint32_t)(rv_ty == 2u) & (uint32_t)((rv_lo & BUSTER_WF_VAL_IMM) != 0u);
                const bool l_is_reg = (lv_lo & BUSTER_WF_VAL_LVAL) == 0u;
                const uint32_t w_bad = (uint32_t)(lsz == 3u) & (uint32_t)(rsz != 3u) & (1u - r_imm_i32);
                const uint32_t n_bad = (uint32_t)(lsz < 2u) & ((uint32_t)l_is_reg | (uint32_t)((push_op | otop) != 0u));
                if (BUSTER_LIKELY(((lv_ty & lm) | (rv_ty & rm) | w_bad | n_bad) == 0u))
                {
                    const uint32_t slot = ((d_osp >> 16) & 7u) + vsp;
                    uint8_t sreg_v;
                    if (l_is_reg)
                    {
                        sreg_v = (uint8_t)(lv_lo & 15u);
                    }
                    else if (slot < 8u || (rv_lo & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) != 0u)
                    {
                        sreg_v = (((lv_lo & BUSTER_WF_VAL_STACK) != 0u || (lv_lo & 15u) != target_reg)
                                      ? target_reg
                                      : (target_reg == WF_REG_R11 ? WF_REG_RCX : WF_REG_R11));
                    }
                    else
                    {
                        sreg_v = (uint8_t)(rv_lo & 15u);
                    }
                    const uint32_t tcls = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (rv_ty & 7u);
                    const uint32_t load_lo = (r_imm_i32 != 0u && lsz == 3u) ? (WF_MOP_MOV_RI32 | (3u << 6))
                                                                            : wf_load_mop_lut[(((rv_lo >> 4) & 3u) << 3) | tcls];
                    wf_store_mop32(eng, mc, load_lo | ((uint32_t)sreg_v << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));
                    mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)sreg_v);
                    if (!l_is_reg)
                    {
                        const uint32_t st_op_sz = (UINT32_C(0xE4A4A6A5) >> (lsz << 3)) & 0xffu;
                        wf_store_mop32(eng, mc++, st_op_sz | ((uint32_t)sreg_v << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));
                    }
                    if (!l_is_reg && slot < 8u && sreg_v != target_reg)
                    {
                        const uint32_t mov_sz = lsz == 3u ? 3u : 2u;
                        wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_MOV_RR, mov_sz, target_reg, sreg_v, 0u, 0u, 0));
                        sreg_v = target_reg;
                    }
                    vtop = wf_val_pack(sreg_v, 0u, lv_ty, 0);
                    d_osp &= ~UINT32_C(0xf000);
                    reduced = true;
                }
            }
            else
            {
                const uint32_t op_idx = op_packed & 15u;
                const uint32_t rv_op_sz = wf_binop_op64[op_idx | (rv_lo & 0x30u)];
                const bool is_cmp = (rv_op_sz & BUSTER_WF_BCMP) != 0u;
                const uint32_t l_eff = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 7u : ((lv_ty & 3u) < 2u ? 2u : (lv_ty & 7u));
                const uint32_t r_eff = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 7u : ((rv_ty & 3u) < 2u ? 2u : (rv_ty & 7u));
                const uint32_t pmask = is_cmp ? BUSTER_WF_TY_ARRAY : ~7u;
                const uint32_t bad_l = lv_ty & ((lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? pmask : ~7u);
                const uint32_t bad_r = rv_ty & ((rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? pmask : ~7u);
                const uint32_t r_imm32 = (uint32_t)(rv_ty == 2u) & (uint32_t)((rv_lo & BUSTER_WF_VAL_IMM) != 0u);
                const uint32_t sz_bad = ((l_eff ^ r_eff) & 1u) & (1u - ((l_eff & 1u) & r_imm32));
                if (BUSTER_LIKELY(((rv_op_sz & 0x100u) | bad_l | bad_r | sz_bad) == 0u && (rv_lo & 0x210u) != 0x10u &&
                                  ((lv_lo & rv_lo) & BUSTER_WF_VAL_IMM) == 0u && (rv_lo & 0x6fu) != (uint32_t)target_reg))
                {
                    const bool cmp_reg_lv = is_cmp && ((lv_lo & 0x30u) == 0u);
                    const uint8_t op_dst = cmp_reg_lv ? (uint8_t)(lv_lo & 15u) : target_reg;
                    const uint32_t l_tcls = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (lv_ty & 7u);
                    wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | ((uint32_t)target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));
                    mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != (uint32_t)target_reg));
                    const uint8_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];
                    const uint32_t sz_bit = (l_eff & 1u) << 6;
                    const uint32_t is_uns_shr = (op_idx == 10u && (l_eff & 4u) != 0u) ? 1u : 0u;
                    wf_store_mop32(eng, mc++, ((rv_op_sz & 0xffu) - is_uns_shr) | sz_bit | ((uint32_t)op_dst << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));
                    wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_SETCC, 2u, target_reg, 0u, cc, 0u, 0));
                    mc += (uint32_t)is_cmp;
                    const uint32_t res_ty = is_cmp ? 2u : ((op_idx == 9u || op_idx == 10u) ? l_eff : (l_eff | r_eff));
                    vtop = (uint64_t)target_reg | ((uint64_t)res_ty << 8);
                    d_osp = (d_osp & ~UINT32_C(0xf000)) | (is_cmp ? ((uint32_t)cc << 12) : 0u);
                    reduced = true;
                }
            }
            if (BUSTER_UNLIKELY(!reduced))
            {
                eng->expr_io[0] = lv;
                eng->expr_io[1] = (uint64_t)tok | ((uint64_t)target_reg << 8);
                eng->expr_io[2] = rv;
                eng->mop_count = mc;
                vtop = wf_expr_binop_io_cold(eng);
                mc = eng->mop_count;
                d_osp = (d_osp & ~UINT32_C(0xf000)) | ((uint32_t)eng->expr_io[3] << 12);
            }
        }
    }
    else if (BUSTER_LIKELY((op_packed & 0x100u) != 0u))
    {
        const uint8_t target_reg = ((push_op | otop) == 0u) ? (uint8_t)((d_osp >> 8) & 15u) : wf_sreg[((d_osp >> 16) & 7u) + vsp];
        const uint8_t uop = (uint8_t)(op_packed & 0xffu);
        const uint32_t rty = wf_val_type(vtop);
        if (uop == WF_TOK_AMP && (vtop & BUSTER_WF_VAL_LVAL) != 0u &&
            ((rty & ~7u) == 0u || ((rty & BUSTER_WF_TY_STRUCT) != 0u && (rty & BUSTER_WF_TY_PTR_MASK) == 0u)))
        {
            const int32_t disp = wf_val_disp(vtop);
            const uint8_t r = wf_val_reg(vtop);
            if (disp != 0)
            {
                wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_LEA_DISP, 3u, target_reg, r, 0u, 0u, disp));
            }
            else if (r != target_reg)
            {
                wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_MOV_RR, 3u, target_reg, r, 0u, 0u, 0));
            }
            const bool bool_pointee = wf_ty_is_bool(rty);
            const uint32_t pty = 3u | (bool_pointee ? 0u : BUSTER_WF_TY_UNSIGNED) | (1u << BUSTER_WF_TY_PTR_SHIFT) |
                                 ((rty & BUSTER_WF_TY_STRUCT) != 0u ? (rty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK))
                                                                    : (((rty & 3u) << BUSTER_WF_TY_PELEM_SHIFT) | ((rty & 4u) << 21)));
            vtop = wf_val_pack(target_reg, 0u, pty, 0);
            d_osp &= ~UINT32_C(0xf000);
        }
        else
        {
            uint32_t cty = 0u;
            if (uop == 0xfeu)
            {
                d_osp -= 0x100000u;
                cty = eng->expr_cast_tys[eng->expr_cast_top + ((d_osp >> 20) & 15u)];
            }
            eng->expr_io[0] = vtop;
            eng->expr_io[1] = (uint64_t)uop | ((uint64_t)target_reg << 8) | ((uint64_t)cty << 16);
            eng->mop_count = mc;
            vtop = wf_expr_unary_io_cold(eng);
            mc = eng->mop_count;
            d_osp = (d_osp & ~UINT32_C(0xf000)) | ((uint32_t)eng->expr_io[3] << 12);
        }
    }
    else
    {
        const uint32_t next_vsp = vsp > 0u ? (vsp - 1u) : 0u;
        const uint32_t treg = ((push_op | otop) == 0u) ? ((d_osp >> 8) & 15u) : (uint32_t)wf_sreg[((d_osp >> 16) & 7u) + next_vsp];
        const uint32_t sc_cond = ((d_osp & 0x80000u) != 0u && (push_op | otop) == 0u) ? 0x1000u : 0u;
        eng->expr_io[0] = (uint64_t)op_packed;
        eng->expr_io[1] = vtop;
        eng->expr_io[2] = (uint64_t)vsp;
        eng->expr_io[3] = (uint64_t)(treg | (((d_osp >> 12) & 15u) << 8) | sc_cond);
        eng->mop_count = mc;
        vtop = wf_expr_sc_reduce_io_cold(eng);
        vsp = (uint32_t)eng->expr_io[2];
        mc = eng->mop_count;
        d_osp = (d_osp & ~UINT32_C(0xf000)) | ((uint32_t)eng->expr_io[3] << 12);
    }
    *pd = d_osp;
    *potop = otop;
    *pvsp = vsp;
    *pmc = mc;
    *pv = vtop;
    return ok;
}

// The operator x is pushed with its left operand v; the next operand starts at p.
WFS_COLD static WfExprOut wfs_opd_flush(WFS_ARGS)
{
    eng->mop_count = mc;
    wf_flush_mops_cold(eng);
    mc = eng->mop_count;
    WFS_OPD();
}

WFS_COLD static WfExprOut wfs_push_slow(WFS_ARGS)
{
    const uint32_t sb = eng->expr_stk_top;
    const uint32_t rslot = ((d >> 16) & 7u) + vsp;
    if (((uint32_t)v & 0x6fu) <= WF_REG_RDX && rslot < 5u)
    {
        const uint8_t nr = wf_sreg[rslot];
        wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_MOV_RR, 3u, nr, wf_val_reg(v), 0u, 0u, 0));
        v = (v & ~UINT64_C(15)) | (uint64_t)nr;
    }
    if (rslot >= 5u)
    {
        eng->expr_io[0] = v;
        eng->expr_io[1] = (uint64_t)x;
        eng->mop_count = mc;
        v = wf_expr_spill_vtop_io_cold(eng);
        mc = eng->mop_count;
    }
    if (sb + vsp + 1u >= BUSTER_WF_EXPR_STACK_CAP || (d & 0x3fu) >= BUSTER_WF_EXPR_OSP_LIMIT)
    {
        wf_fail_cold(eng, "expression stack capacity exceeded");
        WFS_TAIL(wfs_done);
    }
    eng->expr_vstk[sb + vsp++] = v;
    if (otop != 0u)
    {
        eng->expr_ostk[sb + (d & 0x3fu)] = otop;
        d += 1u;
    }
    otop = x & ~UINT32_C(0x8000);
    d &= ~UINT32_C(0xf000);
    if (mc >= BUSTER_WF_MOP_RING_CAP - 128u)
    {
        WFS_TAIL(wfs_opd_flush);
    }
    WFS_OPD();
}

WFS_INL WfExprOut wfs_push(WFS_ARGS)
{
    if (BUSTER_UNLIKELY(((uint32_t)v & 0x6fu) <= WF_REG_RDX || ((d >> 16) & 7u) + vsp >= 5u || (d & 0x3fu) >= BUSTER_WF_EXPR_OSP_LIMIT))
    {
        WFS_TAIL(wfs_push_slow);
    }
    const uint32_t sb = eng->expr_stk_top;
    eng->expr_vstk[sb + vsp] = v;
    vsp += 1u;
    // The slot above the operator stack is free: written always, counted only when there is an operator to keep.
    eng->expr_ostk[sb + (d & 0x3fu)] = otop;
    d = (d + (uint32_t)(otop != 0u)) & ~UINT32_C(0xf000);
    otop = x & ~UINT32_C(0x8000);
    if (BUSTER_UNLIKELY(mc >= BUSTER_WF_MOP_RING_CAP - 128u))
    {
        WFS_TAIL(wfs_opd_flush);
    }
    WFS_OPD();
}

// Reduces for the operator x, 0 at the end of the expression, and goes on with it.
WFS_COLD static WfExprOut wfs_after_cold(WFS_ARGS);
WFS_HOT static WfExprOut wfs_push_shared(WFS_ARGS)
{
    WFS_TAIL(wfs_push);
}
WFS_HOT static WfExprOut wfs_reduce_for(WFS_ARGS)
{
    const uint32_t thresh = x & UINT32_C(0xffff8000);
#pragma clang loop vectorize(disable) unroll(disable)
    do
    {
        if (BUSTER_UNLIKELY(!wfs_reduce(eng, &d, &otop, &vsp, &mc, &v, x)))
        {
            otop = x == 0u ? 0u : otop;
            break;
        }
    } while (otop > thresh);
    if (x == 0u)
    {
        WFS_TAIL(tab->opr[WFS_OTHER]);
    }
    if (BUSTER_UNLIKELY((x & 0x80u) != 0u || (x & 0xffffu) == 0u))
    {
        WFS_TAIL(wfs_after_cold);
    }
    WFS_TAIL(wfs_push_shared);
}

// A binary operator, `=` or a compound assignment at p behind the operand v.
WFS_HOT static WfExprOut wfs_op(WFS_ARGS)
{
    x = wf_op_lut32[eng->tok_kind[p]] | (d & 0xff000000u);
    p += 1u;
    if (otop > (x & UINT32_C(0xffff8000)))
    {
        WFS_TAIL(wfs_reduce_for);
    }
    WFS_TAIL(wfs_push);
}

// Any other operator, exactly as wf_eval_expr takes it: `&&`, `||`, `?`, `:` and `,`. Ends the expression where that does.
WFS_COLD static WfExprOut wfs_infix_cold(WFS_ARGS);

// ---- operand position ----

// A name that is no register, stack or enum value: a file-scope object, a function, a typedef name or a label.
WFS_COLD static WfExprOut wfs_leaf_slow(WFS_ARGS)
{
    const WfBind lb = eng->binds[eng->tok_data[p]];
    eng->mop_count = mc;
    if (BUSTER_UNLIKELY(tab == &wfs_stmt_tab && d == 0x40u && otop == 0u && vsp == 0u))
    {
        const uint8_t k1 = eng->tok_kind[p + 1u];
        if (k1 == WF_TOK_COLON)
        {
            const uint32_t glbl = wf_place_goto_label_cold(eng, eng->tok_data[p]);
            wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)glbl));
            mc = eng->mop_count;
            p += 2u;
            WFS_TAIL(wfs_next);
        }
        if (wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF)
        {
            p = BUSTER_UNLIKELY(wf_ty_is_fn_type(wf_val_type(lb)) && k1 == WF_TOK_IDENT) ? wf_lower_local_decl_cold(eng, p)
                                                                                      : wf_stmt_local_decl_warm(eng, p);
            mc = eng->mop_count;
            WFS_TAIL(wfs_after_stmt);
        }
    }
    v = wf_leaf_warm(eng, p, wf_sreg[((d >> 16) & 7u) + vsp]);
    mc = eng->mop_count;
    p += 1u;
    WFS_OPR();
}

#define WFS_LEAF_ID()                                                                                                                      \
    d &= ~UINT32_C(0xf000);                                                                                                                \
    v = eng->binds[eng->tok_data[p]];                                                                                                      \
    if (BUSTER_UNLIKELY(!wf_bind_is_fast(v)))                                                                                              \
    {                                                                                                                                      \
        WFS_TAIL(wfs_leaf_slow);                                                                                                           \
    }                                                                                                                                      \
    p += 1u
#define WFS_LEAF_INT()                                                                                                                     \
    d &= ~UINT32_C(0xf000);                                                                                                                \
    v = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p]);                                                                 \
    p += 1u

// `[`, a call through a value, `++`, `--` and the members the hot path refuses, at p behind v.
WFS_HOT static WfExprOut wfs_postfix(WFS_ARGS)
{
    d &= ~UINT32_C(0xf000);
    eng->expr_io[0] = v;
    eng->expr_io[1] = (uint64_t)p;
    eng->expr_io[2] = (uint64_t)d;
    eng->expr_io[3] = (uint64_t)vsp;
    eng->mop_count = mc;
    v = wf_expr_postfix_slow_io_cold(eng);
    p = (uint32_t)eng->expr_io[1];
    mc = eng->mop_count;
    WFS_OPR();
}

// `->` or `.` and a name at p behind v.
#define WFS_MEMBER()                                                                                                                       \
    do                                                                                                                                     \
    {                                                                                                                                      \
        const bool is_arr = eng->tok_kind[p] == WF_TOK_ARROW;                                                                              \
        if (BUSTER_UNLIKELY(is_arr && ((uint32_t)v & (BUSTER_WF_VAL_IMM | (BUSTER_WF_TY_ARRAY << 8))) != 0u))                              \
        {                                                                                                                                  \
            WFS_TAIL(wfs_postfix);                                                                                                         \
        }                                                                                                                                  \
        d &= ~UINT32_C(0xf000);                                                                                                            \
        const uint8_t sv = wf_sreg[((d >> 16) & 7u) + vsp];                                                                                \
        uint8_t base_reg = wf_val_reg(v);                                                                                                  \
        const WfVal mf = wf_member_lookup(eng, wf_val_struct_id(v), eng->tok_data[p + 1u]);                                                \
        const uint32_t need_ld = (uint32_t)(is_arr && (v & BUSTER_WF_VAL_LVAL) != 0u);                                                     \
        wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(v)));                                      \
        mc += need_ld;                                                                                                                     \
        base_reg = need_ld ? sv : base_reg;                                                                                                \
        const uint32_t add_disp = is_arr ? 0u : (uint32_t)wf_val_disp(v);                                                                  \
        const uint32_t add_fl = is_arr ? 0u : ((uint32_t)v & BUSTER_WF_VAL_STACK);                                                         \
        v = (uint64_t)((uint32_t)mf | (uint32_t)base_reg | add_fl) | ((uint64_t)((uint32_t)wf_val_disp(mf) + add_disp) << 32);             \
        p += 2u;                                                                                                                           \
    } while (0)

WFS_HOT static WfExprOut wfs_id_op(WFS_ARGS)
{
    WFS_LEAF_ID();
    WFS_TAIL(wfs_op);
}
WFS_HOT static WfExprOut wfs_int_op(WFS_ARGS)
{
    WFS_LEAF_INT();
    WFS_TAIL(wfs_op);
}
WFS_HOT static WfExprOut wfs_mem_op(WFS_ARGS)
{
    WFS_LEAF_ID();
    WFS_MEMBER();
    WFS_TAIL(wfs_op);
}
// A leaf before anything without a handler of its own.
WFS_HOT static WfExprOut wfs_id_any(WFS_ARGS)
{
    WFS_LEAF_ID();
    WFS_OPR();
}
WFS_HOT static WfExprOut wfs_int_any(WFS_ARGS)
{
    WFS_LEAF_INT();
    WFS_OPR();
}
WFS_HOT static WfExprOut wfs_mem_any(WFS_ARGS)
{
    WFS_LEAF_ID();
    WFS_MEMBER();
    WFS_OPR();
}
WFS_HOT static WfExprOut wfs_id_index(WFS_ARGS)
{
    WFS_LEAF_ID();
    WFS_TAIL(wfs_postfix);
}

WFS_HOT static WfExprOut wfs_call(WFS_ARGS)
{
    const uint32_t id = eng->tok_data[p];
    d &= ~UINT32_C(0xf000);
    eng->expr_io[0] = (uint64_t)p;
    eng->expr_io[2] = (uint64_t)d;
    eng->expr_io[3] = (uint64_t)vsp;
    eng->mop_count = mc;
    v = wf_eval_direct_call_hot(eng, id);
    p = (uint32_t)eng->expr_io[0];
    mc = eng->mop_count;
    WFS_OPR();
}

WFS_HOT static WfExprOut wfs_unary(WFS_ARGS)
{
    const uint8_t k = eng->tok_kind[p];
    if (BUSTER_UNLIKELY((wf_role_lut[k] & BUSTER_WF_ROLE_UNARY) == 0u))
    {
        WFS_OPR(); // no operand here: the operator position takes the token, as in wf_eval_expr
    }
    if (otop != 0u)
    {
        if (BUSTER_UNLIKELY((d & 0x3fu) >= BUSTER_WF_EXPR_OSP_LIMIT))
        {
            wf_fail_cold(eng, "expression stack capacity exceeded");
        }
        else
        {
            eng->expr_ostk[eng->expr_stk_top + (d & 0x3fu)] = otop;
            d += 1u;
        }
    }
    otop = (d & 0xff000000u) | 0xe0100u | (uint32_t)k;
    p += 1u;
    WFS_OPD();
}

WFS_HOT static WfExprOut wfs_paren(WFS_ARGS)
{
    d += 0x01000000u;
    p += 1u;
    WFS_OPD();
}

WFS_HOT static WfExprOut wfs_paren_type(WFS_ARGS)
{
    eng->expr_io[0] = (uint64_t)p;
    eng->expr_io[2] = (uint64_t)d;
    eng->expr_io[3] = (uint64_t)vsp;
    eng->expr_io[4] = (uint64_t)otop;
    eng->mop_count = mc;
    const uint32_t lrc = wf_expr_lparen_type_io_cold(eng);
    mc = eng->mop_count;
    if (BUSTER_UNLIKELY(lrc == 0u))
    {
        WFS_TAIL(wfs_paren);
    }
    p = (uint32_t)eng->expr_io[0];
    if (BUSTER_LIKELY(lrc == 1u))
    {
        d = (uint32_t)eng->expr_io[2];
        otop = (uint32_t)eng->expr_io[4];
        WFS_OPD();
    }
    v = eng->expr_io[1];
    d &= ~UINT32_C(0xf000);
    WFS_OPR();
}

WFS_HOT static WfExprOut wfs_paren_name(WFS_ARGS)
{
    if (wf_bind_sym_kind(eng->binds[eng->tok_data[p + 1u]]) == WF_SYM_TYPEDEF)
    {
        WFS_TAIL(wfs_paren_type);
    }
    WFS_TAIL(wfs_paren);
}

WFS_HOT static WfExprOut wfs_rare(WFS_ARGS)
{
    eng->expr_io[0] = (uint64_t)p;
    eng->expr_io[2] = (uint64_t)d;
    eng->expr_io[3] = (uint64_t)vsp;
    eng->mop_count = mc;
    v = wf_expr_rare_atom_warm(eng);
    p = (uint32_t)eng->expr_io[0];
    mc = eng->mop_count;
    d &= ~UINT32_C(0xf000);
    WFS_OPR();
}

// `&&` where an operand belongs is a label's address.
WFS_COLD static WfExprOut wfs_log_opd(WFS_ARGS)
{
    if (eng->tok_kind[p] == WF_TOK_LAND)
    {
        WFS_TAIL(wfs_rare);
    }
    WFS_OPR();
}

WFS_COLD static WfExprOut wfs_extension(WFS_ARGS)
{
    p += 1u;
    WFS_OPD();
}

// No operand here.
WFS_COLD static WfExprOut wfs_none(WFS_ARGS)
{
    WFS_OPR();
}

// ---- operator position ----

WFS_HOT static WfExprOut wfs_p_mem_op(WFS_ARGS)
{
    WFS_MEMBER();
    WFS_TAIL(wfs_op);
}
WFS_HOT static WfExprOut wfs_p_mem(WFS_ARGS)
{
    WFS_MEMBER();
    WFS_OPR();
}

// `)` of a parenthesis inside the expression, at p, before a postfix operator: what stands inside is reduced first.
WFS_HOT static WfExprOut wfs_rp_post(WFS_ARGS)
{
    d -= 0x01000000u;
    p += 1u;
    x = (d & 0xff000000u) | 0xf0000u;
    if (otop > x)
    {
        WFS_TAIL(wfs_reduce_for);
    }
    WFS_OPR();
}

// ---- the end of an expression, by context ----

#define WFS_REDUCE_ALL()                                                                                                                   \
    if (otop != 0u)                                                                                                                        \
    {                                                                                                                                      \
        x = 0u;                                                                                                                            \
        WFS_TAIL(wfs_reduce_for);                                                                                                          \
    }

// An expression statement ends at p.
WFS_COLD static WfExprOut wfs_no_semi(WFS_ARGS)
{
    eng->mop_count = mc;
    wf_fail_expected_semi_cold(eng);
    mc = eng->mop_count;
    WFS_TAIL(wfs_after_stmt);
}
WFS_HOT static WfExprOut wfs_stmt_end(WFS_ARGS)
{
    WFS_REDUCE_ALL();
    if (BUSTER_UNLIKELY(eng->tok_kind[p] != WF_TOK_SEMI))
    {
        WFS_TAIL(wfs_no_semi);
    }
    p += 1u;
    WFS_TAIL(wfs_after_stmt);
}

// The branch of an if or while is written: to its first statement.
WFS_HOT static WfExprOut wfs_cond_open(WFS_ARGS)
{
    eng->expr_cond_false_lbl = wfs_prev_cfl;
    const uint8_t* const kinds = eng->tok_kind;
    p += (uint32_t)(kinds[p] == WF_TOK_RPAREN);
    const uint32_t is_lb = (uint32_t)(kinds[p] == WF_TOK_LBRACE);
    const uint32_t lm = 0u - is_lb;
    const uint8_t nbd = (uint8_t)((eng->tile->brace_depth[p] & lm) | (255u & ~lm));
    p += is_lb;
    uint32_t csp = wfs_ctrl >> 8;
    if (BUSTER_LIKELY(csp < BUSTER_WF_MAX_CONTROL))
    {
        wf_ctrl_push(&eng->ctrl[csp++], (uint8_t)(1u + (wfs_is_while << 1)), nbd, wfs_lbl_head, wfs_lbl_end, 0u, 0u, eng->undo_count);
        wfs_ctrl = (csp << 8) | (uint32_t)nbd;
    }
    else
    {
        wf_fail_cold(eng, "control stack capacity exceeded");
    }
    WFS_TAIL(wfs_next);
}

// The condition of an if or while ends at p.
WFS_COLD static WfExprOut wfs_cond_value(WFS_ARGS)
{
    const uint32_t false_label = wfs_lbl_end;
    const uint32_t vty = wf_val_type(v);
    eng->mop_count = mc;
    if (BUSTER_LIKELY((vty & BUSTER_WF_TY_PTR_MASK) != 0u || (vty & (BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_I128 | BUSTER_WF_TY_STRUCT)) == 0u))
    {
        if (BUSTER_UNLIKELY(wf_val_is_imm(v)))
        {
            if (wf_val_disp(v) == 0)
            {
                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_JMP_REL32, 2u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)false_label));
            }
        }
        else
        {
            uint8_t reg = WF_REG_RAX;
            if ((v & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) == 0u)
            {
                reg = wf_val_reg(v);
            }
            else
            {
                wf_emit_load_warm(eng, v, WF_REG_RAX);
            }
            const uint32_t sz = wf_ty_size_log2(vty);
            wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_TEST_RR, sz < 2u ? 2u : sz, reg, reg, 0u, 0u, 0));
            wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_JCC_REL32, 2u, 0u, 0u, WF_CC_E, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)false_label));
        }
    }
    else
    {
        wf_emit_cond_slow_cold(eng, v, false_label);
    }
    mc = eng->mop_count;
    WFS_TAIL(wfs_cond_open);
}
WFS_HOT static WfExprOut wfs_cond_end(WFS_ARGS)
{
    WFS_REDUCE_ALL();
    const uint32_t cc = (d >> 12) & 15u;
    if (BUSTER_UNLIKELY(cc == 0u || mc == 0u))
    {
        WFS_TAIL(wfs_cond_value);
    }
    if (BUSTER_LIKELY(cc != 1u))
    {
        eng->mops[mc - 1u] = wf_mop_pack(WF_MOP_JCC_REL32, 2u, 0u, 0u, cc ^ 1u, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)wfs_lbl_end);
    }
    WFS_TAIL(wfs_cond_open);
}

WFS_COLD static WfExprOut wfs_ret_cleanup(WFS_ARGS)
{
    eng->mop_count = mc;
    wf_cleanup_return_cold(eng);
    wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_JMP_REL32, 2u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)eng->fn_epilogue_label));
    mc = eng->mop_count;
    WFS_TAIL(wfs_after_stmt);
}
// The jump to the epilogue behind the value.
WFS_HOT static WfExprOut wfs_ret_jump(WFS_ARGS)
{
    p += (uint32_t)(eng->tok_kind[p] == WF_TOK_SEMI);
    if (BUSTER_UNLIKELY(eng->cleanup_count != 0u))
    {
        WFS_TAIL(wfs_ret_cleanup);
    }
    wf_store_mop32(eng, mc, WF_MOP_JMP_REL32 | (2u << 6) | (BUSTER_WF_MOP_FLAG_BRANCH << 20), eng->fn_epilogue_label);
    mc += (uint32_t)(p < wfs_body_end || eng->fn_is_main);
    WFS_TAIL(wfs_after_stmt);
}
// A returned value ends at p.
WFS_COLD static WfExprOut wfs_ret_special(WFS_ARGS)
{
    const uint32_t fty = eng->fn_ret_type;
    const uint32_t rty = wf_val_type(v);
    eng->mop_count = mc;
    if ((fty & (BUSTER_WF_TY_VOID | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_VOID && (rty & (BUSTER_WF_TY_VOID | BUSTER_WF_TY_PTR_MASK)) != BUSTER_WF_TY_VOID)
    {
        wf_fail_return_cold(eng, true);
    }
    const uint32_t fbad = (fty & BUSTER_WF_TY_PTR_MASK) == 0u &&
                          ((fty & (BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PUNSIGNED)) != 0u ||
                           (fty & (BUSTER_WF_TY_I128 | BUSTER_WF_TY_BITFIELD)) == BUSTER_WF_TY_I128);
    const uint32_t rbad = (rty & BUSTER_WF_TY_PTR_MASK) == 0u &&
                          ((rty & (BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PUNSIGNED)) != 0u ||
                           (rty & (BUSTER_WF_TY_I128 | BUSTER_WF_TY_BITFIELD)) == BUSTER_WF_TY_I128);
    if (fbad != 0u || rbad != 0u)
    {
        wf_emit_return_special_cold(eng, v, fty);
    }
    else
    {
        if (((uint32_t)v & 63u) != WF_REG_RAX)
        {
            wf_emit_load_warm(eng, v, WF_REG_RAX);
        }
        if (wf_ty_size_log2(fty) != wf_ty_size_log2(rty) || wf_ty_size_log2(fty) < 2u)
        {
            wf_emit_return_convert_cold(eng, fty, rty);
        }
    }
    mc = eng->mop_count;
    WFS_TAIL(wfs_ret_jump);
}
WFS_HOT static WfExprOut wfs_ret_end(WFS_ARGS)
{
    WFS_REDUCE_ALL();
    const uint32_t fty = eng->fn_ret_type;
    const uint32_t rty = wf_val_type(v);
    // Both of one plain integer or pointer size of 4 or 8 bytes: load it, no conversion. Everything else is checked apart.
    const uint32_t odd = BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PUNSIGNED | BUSTER_WF_TY_I128 | BUSTER_WF_TY_VOID;
    const uint32_t fodd = (fty & BUSTER_WF_TY_PTR_MASK) != 0u ? 0u : (fty & odd);
    const uint32_t rodd = (rty & BUSTER_WF_TY_PTR_MASK) != 0u ? 0u : (rty & odd);
    if (BUSTER_UNLIKELY((fodd | rodd) != 0u || wf_ty_size_log2(fty) != wf_ty_size_log2(rty) || wf_ty_size_log2(fty) < 2u))
    {
        WFS_TAIL(wfs_ret_special);
    }
    if (((uint32_t)v & 63u) != WF_REG_RAX)
    {
        eng->mop_count = mc;
        wf_emit_load_warm(eng, v, WF_REG_RAX);
        mc = eng->mop_count;
    }
    WFS_TAIL(wfs_ret_jump);
}

// The reductions for x are done: a short-circuit or conditional operator, or a postfix operator behind a parenthesis.
WFS_COLD static WfExprOut wfs_after_cold(WFS_ARGS)
{
    if ((x & 0x80u) == 0u)
    {
        WFS_OPR();
    }
    eng->expr_io[0] = (uint64_t)p;
    eng->expr_io[1] = (uint64_t)vsp;
    eng->expr_io[2] = (uint64_t)d;
    eng->expr_io[3] = (uint64_t)otop;
    eng->expr_io[4] = v;
    eng->expr_io[5] = (uint64_t)x;
    eng->mop_count = mc;
    const bool pushed = wf_expr_sc_push_io_cold(eng);
    mc = eng->mop_count;
    if (BUSTER_UNLIKELY(!pushed))
    {
        // A full stack: wf_eval_expr ends here with the operators it still holds.
        otop = 0u;
        d &= ~UINT32_C(0x3f);
        WFS_TAIL(tab->opr[WFS_OTHER]);
    }
    p = (uint32_t)eng->expr_io[0];
    vsp = (uint32_t)eng->expr_io[1];
    d = (uint32_t)eng->expr_io[2] & ~UINT32_C(0xf000);
    otop = (uint32_t)eng->expr_io[3];
    if (mc >= BUSTER_WF_MOP_RING_CAP - 128u)
    {
        WFS_TAIL(wfs_opd_flush);
    }
    WFS_OPD();
}

WFS_COLD static WfExprOut wfs_infix_cold(WFS_ARGS)
{
    x = wf_op_lut32[eng->tok_kind[p]];
    if (x >= 0x100000u)
    {
        x = (d >= 0x01000000u || ((x & 1u) != 0u && (d & 0x40u) != 0u)) ? (d & 0xff000000u) | (x & 0xfffffu) : 0u;
    }
    else
    {
        x |= d & 0xff000000u;
    }
    if (x == 0u)
    {
        WFS_TAIL(tab->opr[WFS_OTHER]);
    }
    p += 1u;
    if (otop > (x & UINT32_C(0xffff8000)))
    {
        WFS_TAIL(wfs_reduce_for);
    }
    WFS_TAIL(wfs_after_cold);
}

// The handlers that end an expression, once for each context C: `;`, `)` and its joined forms, behind a leaf or in the operator position.
#define WFS_CONTEXT(C)                                                                                                                     \
    WFS_HOT static WfExprOut wfs_##C##_rp(WFS_ARGS)                                                                                        \
    {                                                                                                                                      \
        if (d < 0x01000000u)                                                                                                               \
        {                                                                                                                                  \
            WFS_TAIL(wfs_##C##_end);                                                                                                       \
        }                                                                                                                                  \
        d -= 0x01000000u;                                                                                                                  \
        p += 1u;                                                                                                                           \
        WFS_OPR();                                                                                                                         \
    }                                                                                                                                      \
    WFS_HOT static WfExprOut wfs_##C##_rpsemi(WFS_ARGS)                                                                                    \
    {                                                                                                                                      \
        if (d >= 0x01000000u)                                                                                                              \
        {                                                                                                                                  \
            d -= 0x01000000u;                                                                                                              \
            p += 1u;                                                                                                                       \
        }                                                                                                                                  \
        WFS_TAIL(wfs_##C##_end);                                                                                                           \
    }                                                                                                                                      \
    WFS_HOT static WfExprOut wfs_##C##_rpbin(WFS_ARGS)                                                                                     \
    {                                                                                                                                      \
        if (d < 0x01000000u)                                                                                                               \
        {                                                                                                                                  \
            WFS_TAIL(wfs_##C##_end);                                                                                                       \
        }                                                                                                                                  \
        d -= 0x01000000u;                                                                                                                  \
        p += 1u;                                                                                                                           \
        WFS_TAIL(wfs_op);                                                                                                                  \
    }                                                                                                                                      \
    WFS_COLD static WfExprOut wfs_##C##_rppost(WFS_ARGS)                                                                                   \
    {                                                                                                                                      \
        if (d < 0x01000000u)                                                                                                               \
        {                                                                                                                                  \
            WFS_TAIL(wfs_##C##_end);                                                                                                       \
        }                                                                                                                                  \
        WFS_TAIL(wfs_rp_post);                                                                                                             \
    }

// Leaf and end in one shape: a stub of the leaf before the context's end.
#define WFS_ENDS(C, L, LEAF)                                                                                                               \
    WFS_HOT static WfExprOut wfs_##C##_##L##_semi(WFS_ARGS)                                                                                \
    {                                                                                                                                      \
        LEAF;                                                                                                                              \
        WFS_TAIL(wfs_##C##_end);                                                                                                           \
    }                                                                                                                                      \
    WFS_HOT static WfExprOut wfs_##C##_##L##_rp(WFS_ARGS)                                                                                  \
    {                                                                                                                                      \
        LEAF;                                                                                                                              \
        WFS_TAIL(wfs_##C##_rp);                                                                                                            \
    }
#define WFS_ENDS2(C, L, LEAF)                                                                                                              \
    WFS_HOT static WfExprOut wfs_##C##_##L##_rpsemi(WFS_ARGS)                                                                              \
    {                                                                                                                                      \
        LEAF;                                                                                                                              \
        WFS_TAIL(wfs_##C##_rpsemi);                                                                                                        \
    }                                                                                                                                      \
    WFS_HOT static WfExprOut wfs_##C##_##L##_rpbin(WFS_ARGS)                                                                               \
    {                                                                                                                                      \
        LEAF;                                                                                                                              \
        WFS_TAIL(wfs_##C##_rpbin);                                                                                                         \
    }

// The expression ends for a caller in C: an argument, an initializer, an index.
WFS_HOT static WfExprOut wfs_c_end(WFS_ARGS)
{
    WFS_REDUCE_ALL();
    eng->mop_count = mc;
    return (WfExprOut){ .v = v, .next_p = p, .cc = (d >> 12) & 15u };
}

WFS_CONTEXT(stmt)
WFS_CONTEXT(cond)
WFS_CONTEXT(ret)
WFS_CONTEXT(c)
WFS_HOT static WfExprOut wfs_c_comma(WFS_ARGS)
{
    if (BUSTER_UNLIKELY(d >= 0x01000000u || (d & 0x40u) != 0u))
    {
        WFS_TAIL(wfs_infix_cold);
    }
    WFS_TAIL(wfs_c_end);
}
WFS_HOT static WfExprOut wfs_c_id_comma(WFS_ARGS)
{
    WFS_LEAF_ID();
    WFS_TAIL(wfs_c_comma);
}
WFS_HOT static WfExprOut wfs_c_int_comma(WFS_ARGS)
{
    WFS_LEAF_INT();
    WFS_TAIL(wfs_c_comma);
}
WFS_HOT static WfExprOut wfs_c_mem_comma(WFS_ARGS)
{
    WFS_LEAF_ID();
    WFS_MEMBER();
    WFS_TAIL(wfs_c_comma);
}
WFS_ENDS(c, id, WFS_LEAF_ID())
WFS_ENDS2(c, id, WFS_LEAF_ID())
WFS_ENDS(c, int, WFS_LEAF_INT())
WFS_ENDS2(c, int, WFS_LEAF_INT())
WFS_ENDS(c, mem, WFS_LEAF_ID(); WFS_MEMBER())
#define wfs_c_mem_rpsemi wfs_c_mem_rp
#define wfs_c_mem_rpbin wfs_c_mem_rp
WFS_ENDS(stmt, id, WFS_LEAF_ID())
WFS_ENDS2(stmt, id, WFS_LEAF_ID())
WFS_ENDS(stmt, int, WFS_LEAF_INT())
WFS_ENDS2(stmt, int, WFS_LEAF_INT())
WFS_ENDS(stmt, mem, WFS_LEAF_ID(); WFS_MEMBER())
WFS_ENDS(cond, id, WFS_LEAF_ID())
WFS_ENDS2(cond, id, WFS_LEAF_ID())
WFS_ENDS(cond, int, WFS_LEAF_INT())
WFS_ENDS2(cond, int, WFS_LEAF_INT())
WFS_ENDS(cond, mem, WFS_LEAF_ID(); WFS_MEMBER())
#define wfs_stmt_mem_rpsemi wfs_stmt_mem_rp
#define wfs_stmt_mem_rpbin wfs_stmt_mem_rp
#define wfs_cond_mem_rpsemi wfs_cond_mem_rp
#define wfs_cond_mem_rpbin wfs_cond_mem_rp
#define wfs_ret_id_semi wfs_id_any
#define wfs_ret_id_rp wfs_id_any
#define wfs_ret_id_rpsemi wfs_id_any
#define wfs_ret_id_rpbin wfs_id_any
#define wfs_ret_int_semi wfs_int_any
#define wfs_ret_int_rp wfs_int_any
#define wfs_ret_int_rpsemi wfs_int_any
#define wfs_ret_int_rpbin wfs_int_any
#define wfs_ret_mem_semi wfs_mem_any
#define wfs_ret_mem_rp wfs_mem_any
#define wfs_ret_mem_rpsemi wfs_mem_any
#define wfs_ret_mem_rpbin wfs_mem_any

#define WFS_OPD_LEAF(C, B, L)                                                                                                              \
    [(B) + WFS_F_OTHER] = wfs_##L##_any, [(B) + WFS_F_SEMI] = wfs_##C##_##L##_semi, [(B) + WFS_F_COMMA] = wfs_##L##_any,                   \
    [(B) + WFS_F_RP] = wfs_##C##_##L##_rp, [(B) + WFS_F_RB] = wfs_##L##_any, [(B) + WFS_F_BIN] = wfs_##L##_op,                             \
    [(B) + WFS_F_ASG] = wfs_##L##_op, [(B) + WFS_F_OPASG] = wfs_##L##_op, [(B) + WFS_F_LOG] = wfs_##L##_any,                               \
    [(B) + WFS_F_CALL] = wfs_##L##_any, [(B) + WFS_F_IDX] = wfs_##L##_any, [(B) + WFS_F_RPSEMI] = wfs_##C##_##L##_rpsemi,                  \
    [(B) + WFS_F_RPLK] = wfs_##C##_##L##_rp, [(B) + WFS_F_RPRP] = wfs_##C##_##L##_rp, [(B) + WFS_F_RPBIN] = wfs_##C##_##L##_rpbin,         \
    [(B) + WFS_F_RPPOST] = wfs_##L##_any

// clang-format off
#define WFS_OPD_COMMON(C)                                                                                                                   \
    [0 ... WFS_COUNT - 1] = wfs_none,                                                                                                       \
    WFS_OPD_LEAF(C, WFS_ID, id),                                                                                                            \
    [WFS_ID + WFS_F_CALL] = wfs_call,                                                                                                       \
    [WFS_ID + WFS_F_IDX] = wfs_id_index,                                                                                                    \
    WFS_OPD_LEAF(C, WFS_INT, int),                                                                                                          \
    WFS_OPD_LEAF(C, WFS_MEM, mem),                                                                                                          \
    [WFS_SET_INT] = wfs_id_op, [WFS_SET_ID] = wfs_id_op,                                                                                    \
    [WFS_RARE] = wfs_rare, [WFS_NOT] = wfs_unary, [WFS_INCDEC] = wfs_unary, [WFS_EXT] = wfs_extension,                                      \
    [WFS_LP] = wfs_paren, [WFS_LP_TY] = wfs_paren_type, [WFS_LP_ID] = wfs_paren_name,                                                       \
    [WFS_PUNCT + WFS_F_BIN] = wfs_unary, [WFS_PUNCT + WFS_F_LOG] = wfs_log_opd
#define WFS_OPR_COMMON(C)                                                                                                                  \
    [0 ... WFS_COUNT - 1] = wfs_##C##_end,                                                                                                  \
    [WFS_MEMB + 0 ... WFS_MEMB + 15] = wfs_p_mem,                                                                                           \
    [WFS_MEMB + WFS_F_BIN ... WFS_MEMB + WFS_F_OPASG] = wfs_p_mem_op,                                                                       \
    [WFS_LP] = wfs_postfix, [WFS_LP_TY] = wfs_postfix, [WFS_LP_ID] = wfs_postfix, [WFS_INCDEC] = wfs_postfix,                               \
    [WFS_PUNCT + WFS_F_IDX] = wfs_postfix,                                                                                                  \
    [WFS_PUNCT + WFS_F_BIN ... WFS_PUNCT + WFS_F_OPASG] = wfs_op,                                                                           \
    [WFS_PUNCT + WFS_F_LOG] = wfs_infix_cold, [WFS_PUNCT + WFS_F_COMMA] = wfs_infix_cold, [WFS_INFIX] = wfs_infix_cold,                     \
    [WFS_PUNCT + WFS_F_RP] = wfs_##C##_rp, [WFS_PUNCT + WFS_F_RPLK] = wfs_##C##_rp, [WFS_PUNCT + WFS_F_RPRP] = wfs_##C##_rp,                \
    [WFS_PUNCT + WFS_F_RPSEMI] = wfs_##C##_rpsemi, [WFS_PUNCT + WFS_F_RPBIN] = wfs_##C##_rpbin,                                             \
    [WFS_PUNCT + WFS_F_RPPOST] = wfs_##C##_rppost
// clang-format on

// ---- statement starts ----

WFS_HOT static WfExprOut wfs_s_other(WFS_ARGS)
{
    eng->mop_count = mc;
    const uint64_t cr = wf_stmt_ctrl_warm(eng, p, wfs_ctrl >> 8);
    p = (uint32_t)cr;
    wfs_ctrl = (uint32_t)(cr >> 32);
    mc = eng->mop_count;
    WFS_TAIL(wfs_next);
}

WFS_HOT static WfExprOut wfs_s_decl(WFS_ARGS)
{
    eng->mop_count = mc;
    p = wf_stmt_local_decl_warm(eng, p);
    mc = eng->mop_count;
    WFS_TAIL(wfs_after_stmt);
}

WFS_HOT static WfExprOut wfs_s_semi(WFS_ARGS)
{
    p += 1u;
    WFS_TAIL(wfs_after_stmt);
}

// A name before anything without a statement handler: a label, a declaration through a typedef name, or an expression.
WFS_HOT static WfExprOut wfs_s_name(WFS_ARGS)
{
    const WfBind lb = eng->binds[eng->tok_data[p]];
    if (wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF || eng->tok_kind[p + 1u] == WF_TOK_COLON)
    {
        WFS_TAIL(wfs_leaf_slow);
    }
    WFS_TAIL(wfs_id_any);
}

WFS_HOT static WfExprOut wfs_s_call(WFS_ARGS)
{
    if (BUSTER_UNLIKELY(wf_bind_sym_kind(eng->binds[eng->tok_data[p]]) == WF_SYM_TYPEDEF))
    {
        WFS_TAIL(wfs_leaf_slow);
    }
    WFS_TAIL(wfs_call);
}

// `x = 1 ;` and `x = y ;` between plain registers and frame slots.
WFS_HOT static WfExprOut wfs_s_set(WFS_ARGS)
{
    const uint32_t* const datas = eng->tok_data;
    const bool is_int = wf_shape[p] == WFS_SET_INT;
    const WfBind lb = eng->binds[datas[p]];
    const uint32_t lv_lo = (uint32_t)lb;
    const uint32_t lty = lv_lo >> 8;
    const uint32_t lsz = (lty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (lty & 3u);
    const uint32_t lrm = (lty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
    const bool l_is_reg = (lv_lo & BUSTER_WF_VAL_LVAL) == 0u;
    const WfVal rb = is_int ? wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)datas[p + 2u]) : eng->binds[datas[p + 2u]];
    const uint32_t rv_lo = (uint32_t)rb;
    const uint32_t rty = rv_lo >> 8;
    const uint32_t rsz = (rty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (rty & 3u);
    const uint32_t rrm = (rty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
    if (BUSTER_UNLIKELY(!(wf_bind_is_fast(lb) && (lty & lrm) == 0u && (!l_is_reg || lsz >= 2u) && (is_int || wf_bind_is_fast(rb)) &&
                          (rty & rrm) == 0u && (lsz < 3u || rsz == 3u || is_int))))
    {
        WFS_TAIL(wfs_id_op);
    }
    const uint8_t dst_r = l_is_reg ? (uint8_t)(lv_lo & 15u)
                                   : ((rv_lo & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) == 0u ? (uint8_t)(rv_lo & 15u) : WF_REG_RAX);
    if (l_is_reg || (rv_lo & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) != 0u)
    {
        const uint32_t tcls = (rty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (rty & 7u);
        const uint32_t ld_op = (is_int && lsz == 3u) ? (WF_MOP_MOV_RI32 | (3u << 6)) : wf_load_mop_lut[(((rv_lo >> 4) & 3u) << 3) | tcls];
        wf_store_mop32(eng, mc, ld_op | ((uint32_t)dst_r << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rb >> 32));
        mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)dst_r);
    }
    if (!l_is_reg)
    {
        const uint32_t st_op_sz = (UINT32_C(0xE4A4A6A5) >> (lsz << 3)) & 0xffu;
        wf_store_mop32(eng, mc++, st_op_sz | ((uint32_t)dst_r << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lb >> 32));
    }
    p += 4u;
    WFS_TAIL(wfs_after_stmt);
}

WFS_HOT static WfExprOut wfs_s_paren(WFS_ARGS)
{
    uint64_t sig8 = 0u;
    memcpy(&sig8, eng->tok_kind + p + 1u, 8u);
    // `((void)(0));`, what a disabled assert leaves
    const uint64_t pat = (uint64_t)WF_TOK_LPAREN | ((uint64_t)WF_TOK_KW_VOID << 8) | ((uint64_t)WF_TOK_RPAREN << 16) |
                         ((uint64_t)WF_TOK_LPAREN << 24) | ((uint64_t)WF_TOK_INT << 32) | ((uint64_t)WF_TOK_RPAREN << 40) |
                         ((uint64_t)WF_TOK_RPAREN << 48) | ((uint64_t)WF_TOK_SEMI << 56);
    if (sig8 == pat)
    {
        p += 9u;
        WFS_TAIL(wfs_after_stmt);
    }
    WFS_TAIL(wfs_paren);
}

WFS_COLD static WfExprOut wfs_s_op(WFS_ARGS)
{
    if ((wf_role_lut[eng->tok_kind[p]] & BUSTER_WF_ROLE_UNARY) != 0u)
    {
        WFS_TAIL(wfs_unary);
    }
    WFS_TAIL(wfs_s_other);
}

WFS_HOT static WfExprOut wfs_s_if(WFS_ARGS)
{
    const uint32_t w = (uint32_t)(wf_shape[p] == WFS_WHILE);
    p += 1u;
    if (BUSTER_UNLIKELY(eng->tok_kind[p] != WF_TOK_LPAREN))
    {
        WFS_TAIL(wfs_next);
    }
    p += 1u;
    const uint32_t lbl0 = eng->label_count;
    wf_store_mop32(eng, mc, WF_MOP_LABEL | (BUSTER_WF_MOP_FLAG_LABEL << 20), lbl0);
    mc += w;
    eng->label_count = lbl0 + w + 1u;
    wfs_is_while = w;
    wfs_lbl_head = lbl0;
    wfs_lbl_end = lbl0 + w;
    wfs_prev_cfl = eng->expr_cond_false_lbl;
    eng->expr_cond_false_lbl = lbl0 + w;
    d = 0x80040u;
    tab = &wfs_cond_tab;
    if (BUSTER_UNLIKELY(eng->tok_kind[p] == WF_TOK_RPAREN))
    {
        d |= 0x1000u; // no condition: nothing to branch on
        WFS_TAIL(wfs_cond_end);
    }
    WFS_OPD();
}

WFS_HOT static WfExprOut wfs_s_ret(WFS_ARGS)
{
    p += 1u;
    tab = &wfs_ret_tab;
    WFS_OPD();
}
WFS_HOT static WfExprOut wfs_s_ret_leaf(WFS_ARGS)
{
    const uint32_t dat = eng->tok_data[p + 1u];
    const uint8_t k = eng->tok_kind[p + 1u];
    if (k == WF_TOK_IDENT)
    {
        v = eng->binds[dat];
        if (BUSTER_UNLIKELY(!wf_bind_is_fast(v)))
        {
            WFS_TAIL(wfs_s_ret);
        }
    }
    else
    {
        v = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), (int32_t)dat);
    }
    p += 2u;
    tab = &wfs_ret_tab;
    WFS_TAIL(wfs_ret_end);
}
WFS_HOT static WfExprOut wfs_s_ret_semi(WFS_ARGS)
{
    if (BUSTER_UNLIKELY((eng->fn_ret_type & (BUSTER_WF_TY_VOID | BUSTER_WF_TY_PTR_MASK)) != BUSTER_WF_TY_VOID))
    {
        eng->mop_count = mc;
        wf_fail_return_cold(eng, false);
        mc = eng->mop_count;
    }
    p += 1u;
    WFS_TAIL(wfs_ret_jump);
}

WFS_HOT static WfExprOut wfs_s_open(WFS_ARGS)
{
    uint32_t csp = wfs_ctrl >> 8;
    if (BUSTER_LIKELY(csp < BUSTER_WF_MAX_CONTROL))
    {
        const uint8_t nbd = eng->tile->brace_depth[p];
        wf_ctrl_push(&eng->ctrl[csp++], 5u, nbd, 0u, 0u, 0u, 0u, eng->undo_count);
        wfs_ctrl = (csp << 8) | (uint32_t)nbd;
    }
    else
    {
        wf_fail_cold(eng, "control stack capacity exceeded");
    }
    p += 1u;
    WFS_TAIL(wfs_next);
}

WFS_HOT static WfExprOut wfs_s_close(WFS_ARGS)
{
    const uint8_t* const kinds = eng->tok_kind;
    const uint8_t* const bdepths = eng->tile->brace_depth;
    uint32_t ctrl_st = wfs_ctrl;
    const uint8_t closed_d = (uint8_t)(bdepths[p] + 1u);
    if (BUSTER_UNLIKELY((eng->tag_undo_count | eng->cleanup_count) != 0u))
    {
        eng->mop_count = mc;
        if (eng->tag_undo_count != 0u)
        {
            wf_tag_pop_to_brace_cold(eng, bdepths[p]);
        }
        if (eng->cleanup_count != 0u)
        {
            wf_cleanup_close_cold(eng, closed_d);
        }
        mc = eng->mop_count;
    }
    p += 1u;
#pragma clang loop vectorize(disable) unroll(disable)
    while ((uint8_t)ctrl_st >= closed_d)
    {
        uint32_t csp = ctrl_st >> 8;
        const WfCtrlFrame* const top = &eng->ctrl[csp - 1u];
        if (BUSTER_UNLIKELY(top->kind == 4u || top->kind >= 6u))
        {
            eng->mop_count = mc;
            const uint64_t cr = wf_close_brace_for_warm(eng, p, wfs_body_end, csp, closed_d);
            p = (uint32_t)cr;
            ctrl_st = (uint32_t)(cr >> 32);
            mc = eng->mop_count;
            break;
        }
        const WfCtrlFrame fr = eng->ctrl[--csp];
        if (fr.undo_mark < eng->undo_count)
        {
            wf_bind_pop_to(eng, fr.undo_mark);
        }
        if (BUSTER_UNLIKELY(((uint32_t)(fr.kind ^ 1u) | (uint32_t)(kinds[p] ^ WF_TOK_KW_ELSE)) == 0u))
        {
            const uint32_t lbl_after = eng->label_count++;
            wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_JMP_REL32, 2u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)lbl_after));
            wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)fr.lbl_end));
            p += 1u;
            const uint32_t is_lb = (uint32_t)(kinds[p] == WF_TOK_LBRACE);
            const uint32_t lm = 0u - is_lb;
            const uint8_t nbd = (uint8_t)((bdepths[p] & lm) | (255u & ~lm));
            p += is_lb;
            wf_ctrl_push(&eng->ctrl[csp++], 2u, nbd, 0u, lbl_after, 0u, 0u, eng->undo_count);
            ctrl_st = (csp << 8) | (uint32_t)nbd;
            break;
        }
        const uint32_t nbd = (uint32_t)eng->ctrl[csp - 1u].target_bdepth;
        ctrl_st = (csp << 8) | nbd;
        if (fr.kind == 3u)
        {
            wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_JMP_REL32, 2u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)fr.lbl_head));
        }
        if (fr.kind != 5u)
        {
            wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)fr.lbl_end));
        }
    }
    wfs_ctrl = ctrl_st;
    WFS_TAIL(wfs_next);
}

// clang-format off
static const WfsTab wfs_stmt_tab __attribute__((aligned(64))) = { .opd = { WFS_OPD_COMMON(stmt) }, .opr = { WFS_OPR_COMMON(stmt) } };
static const WfsTab wfs_cond_tab __attribute__((aligned(64))) = { .opd = { WFS_OPD_COMMON(cond) }, .opr = { WFS_OPR_COMMON(cond) } };
static const WfsTab wfs_ret_tab __attribute__((aligned(64))) = { .opd = { WFS_OPD_COMMON(ret) }, .opr = { WFS_OPR_COMMON(ret) } };
static const WfsTab wfs_c_tab __attribute__((aligned(64))) = {
    .opd = {
        WFS_OPD_COMMON(c),
        [WFS_ID + WFS_F_COMMA] = wfs_c_id_comma, [WFS_INT + WFS_F_COMMA] = wfs_c_int_comma, [WFS_MEM + WFS_F_COMMA] = wfs_c_mem_comma,
        [WFS_ID + WFS_F_RB] = wfs_c_id_semi, [WFS_INT + WFS_F_RB] = wfs_c_int_semi, [WFS_MEM + WFS_F_RB] = wfs_c_mem_semi,
    },
    .opr = {
        WFS_OPR_COMMON(c),
        [WFS_PUNCT + WFS_F_COMMA] = wfs_c_comma,
    },
};

static const WfsFn wfs_stmt[WFS_COUNT] __attribute__((aligned(64))) = {
    [0 ... WFS_COUNT - 1] = wfs_s_other,
    WFS_OPD_LEAF(stmt, WFS_ID, id),
    [WFS_ID + WFS_F_OTHER] = wfs_s_name, [WFS_ID + WFS_F_CALL] = wfs_s_call, [WFS_ID + WFS_F_IDX] = wfs_id_index,
    WFS_OPD_LEAF(stmt, WFS_MEM, mem),
    [WFS_SET_INT] = wfs_s_set, [WFS_SET_ID] = wfs_s_set,
    [WFS_IF] = wfs_s_if, [WFS_WHILE] = wfs_s_if,
    [WFS_RET] = wfs_s_ret, [WFS_RET_SEMI] = wfs_s_ret_semi, [WFS_RET_LEAF] = wfs_s_ret_leaf,
    [WFS_DECL] = wfs_s_decl, [WFS_LK] = wfs_s_open, [WFS_RK] = wfs_s_close, [WFS_RK_ELSE] = wfs_s_close,
    [WFS_NOT] = wfs_unary, [WFS_INCDEC] = wfs_unary,
    [WFS_LP] = wfs_s_paren, [WFS_LP_TY] = wfs_paren_type, [WFS_LP_ID] = wfs_paren_name,
    [WFS_PUNCT + WFS_F_SEMI] = wfs_s_semi, [WFS_PUNCT + WFS_F_BIN] = wfs_s_op,
};
// clang-format on

// ---- the shapes ----

// By token kind: the raw follow class, the code of a token by itself, and what a `(` asks of its successors (1 a type starts, 2 it may end a
// typedef name's declarator).
static const uint8_t wf_shape_raw[128] __attribute__((aligned(64))) = {
    [WF_TOK_SEMI] = WFS_F_SEMI, [WF_TOK_COMMA] = WFS_F_COMMA, [WF_TOK_RPAREN] = WFS_F_RP, [WF_TOK_RBRACKET] = WFS_F_RB,
    [WF_TOK_BITOR ... WF_TOK_PERCENT] = WFS_F_BIN, [WF_TOK_ASSIGN] = WFS_F_ASG, [WF_TOK_ADD_ASSIGN ... WF_TOK_SHR_ASSIGN] = WFS_F_OPASG,
    [WF_TOK_LOR] = WFS_F_LOG, [WF_TOK_LAND] = WFS_F_LOG, [WF_TOK_LPAREN] = WFS_F_CALL, [WF_TOK_LBRACKET] = WFS_F_IDX,
    [WF_TOK_DOT] = WFS_R_MEMB, [WF_TOK_ARROW] = WFS_R_MEMB, [WF_TOK_DEC] = WFS_R_INCDEC, [WF_TOK_INC] = WFS_R_INCDEC, [WF_TOK_LBRACE] = WFS_R_LK,
};
static const uint8_t wf_shape_own[192] __attribute__((aligned(64))) = {
    [0 ... 191] = WFS_OTHER,
    [WF_TOK_STR] = WFS_RARE, [WF_TOK_CHAR] = WFS_RARE, [WF_TOK_INT64] = WFS_RARE, [WF_TOK_FLOAT] = WFS_RARE,
    [WF_TOK_KW_SIZEOF ... 191] = WFS_RARE,
    [WF_TOK_SEMI] = WFS_PUNCT + WFS_F_SEMI, [WF_TOK_COMMA] = WFS_PUNCT + WFS_F_COMMA, [WF_TOK_RPAREN] = WFS_PUNCT + WFS_F_RP,
    [WF_TOK_RBRACKET] = WFS_PUNCT + WFS_F_RB, [WF_TOK_LBRACKET] = WFS_PUNCT + WFS_F_IDX, [WF_TOK_LPAREN] = WFS_LP,
    [WF_TOK_BITOR ... WF_TOK_PERCENT] = WFS_PUNCT + WFS_F_BIN, [WF_TOK_ASSIGN] = WFS_PUNCT + WFS_F_ASG,
    [WF_TOK_ADD_ASSIGN ... WF_TOK_SHR_ASSIGN] = WFS_PUNCT + WFS_F_OPASG, [WF_TOK_LOR] = WFS_PUNCT + WFS_F_LOG, [WF_TOK_LAND] = WFS_PUNCT + WFS_F_LOG,
    [WF_TOK_COLON] = WFS_INFIX, [WF_TOK_QUESTION] = WFS_INFIX, [WF_TOK_BITNOT] = WFS_NOT, [WF_TOK_LNOT] = WFS_NOT,
    [WF_TOK_KW_REAL] = WFS_NOT, [WF_TOK_KW_IMAG] = WFS_NOT, [WF_TOK_DEC] = WFS_INCDEC, [WF_TOK_INC] = WFS_INCDEC,
    [WF_TOK_KW_IF] = WFS_IF, [WF_TOK_KW_WHILE] = WFS_WHILE, [WF_TOK_KW_RETURN] = WFS_RET, [WF_TOK_LBRACE] = WFS_LK, [WF_TOK_RBRACE] = WFS_RK,
    [WF_TOK_KW_EXTENSION] = WFS_EXT,
    [WF_TOK_KW_FLOAT128] = WFS_DECL, [WF_TOK_KW_VOID] = WFS_DECL, [WF_TOK_KW_CHAR] = WFS_DECL, [WF_TOK_KW_SHORT] = WFS_DECL, [WF_TOK_KW_INT] = WFS_DECL,
    [WF_TOK_KW_LONG] = WFS_DECL, [WF_TOK_KW_UNSIGNED] = WFS_DECL, [WF_TOK_KW_STRUCT] = WFS_DECL, [WF_TOK_KW_CONST] = WFS_DECL,
};
// Raw class to follow code, for a token by itself and for the token behind a `)`.
static const uint8_t wf_shape_follow[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0, 0, 0, 0, 0 };
static const uint8_t wf_shape_rp[16] = {
    WFS_F_RP, WFS_F_RPSEMI, WFS_F_RP, WFS_F_RPRP, WFS_F_RP, WFS_F_RPBIN, WFS_F_RP, WFS_F_RP, WFS_F_RP, WFS_F_RPPOST, WFS_F_RPPOST, WFS_F_RPPOST, WFS_F_RPPOST, WFS_F_RPLK, WFS_F_RP, WFS_F_RP,
};
static uint8_t wf_shape_ty[192] __attribute__((aligned(64)));

static __attribute__((noinline)) void wf_shape_ty_make(void)
{
    for (uint32_t k = 0u; k < 192u; k += 1u)
    {
        wf_shape_ty[k] = (uint8_t)(((wf_role_lut[k] & BUSTER_WF_ROLE_TYPE_START) != 0u || k == WF_TOK_LBRACE ? 1u : 0u) |
                                   ((wf_role_lut[k] & BUSTER_WF_ROLE_AFTER_TDEF) != 0u ? 2u : 0u));
    }
}

// The shapes of tokens from to end - 1, from their kinds: 64 at a time, looking four tokens ahead.
static __attribute__((noinline)) void wf_shape_make(const uint8_t* restrict kinds, uint32_t from, uint32_t end)
{
    if (BUSTER_UNLIKELY(wf_shape_ty[WF_TOK_LBRACE] == 0u))
    {
        wf_shape_ty_make();
    }
    const __m512i raw_a = _mm512_load_si512(wf_shape_raw);
    const __m512i raw_b = _mm512_load_si512(wf_shape_raw + 64);
    const __m512i own_a = _mm512_load_si512(wf_shape_own);
    const __m512i own_b = _mm512_load_si512(wf_shape_own + 64);
    const __m512i own_c = _mm512_load_si512(wf_shape_own + 128);
    const __m512i ty_a = _mm512_load_si512(wf_shape_ty);
    const __m512i ty_b = _mm512_load_si512(wf_shape_ty + 64);
    const __m512i ty_c = _mm512_load_si512(wf_shape_ty + 128);
    const __m512i fol = _mm512_broadcast_i32x4(_mm_loadu_si128((const __m128i*)wf_shape_follow));
    const __m512i frp = _mm512_broadcast_i32x4(_mm_loadu_si128((const __m128i*)wf_shape_rp));
    const __m512i rp = _mm512_set1_epi8(WFS_F_RP);
    const __m512i one = _mm512_set1_epi8(WF_TOK_IDENT);
    const __m512i two = _mm512_set1_epi8(WF_TOK_INT);
#define WFS_RAW(k) _mm512_maskz_permutex2var_epi8(_knot_mask64(_mm512_movepi8_mask(k)), raw_a, k, raw_b)
#define WFS_JOIN(a, b) _mm512_mask_shuffle_epi8(_mm512_shuffle_epi8(fol, a), _mm512_cmpeq_epi8_mask(a, rp), frp, b)
    for (uint32_t i = from; i < end; i += 64u)
    {
        const __m512i k0 = _mm512_loadu_si512(kinds + i);
        const __m512i k1 = _mm512_loadu_si512(kinds + i + 1u);
        const __m512i k2 = _mm512_loadu_si512(kinds + i + 2u);
        const __m512i k3 = _mm512_loadu_si512(kinds + i + 3u);
        const __m512i k4 = _mm512_loadu_si512(kinds + i + 4u);
        const __m512i r0 = WFS_RAW(k0);
        const __m512i r1 = WFS_RAW(k1);
        const __m512i r2 = WFS_RAW(k2);
        const __m512i r3 = WFS_RAW(k3);
        const __m512i r4 = WFS_RAW(k4);
        const __mmask64 id0 = _mm512_cmpeq_epi8_mask(k0, one);
        const __mmask64 id1 = _mm512_cmpeq_epi8_mask(k1, one);
        const __mmask64 id2 = _mm512_cmpeq_epi8_mask(k2, one);
        const __mmask64 in0 = _mm512_cmpeq_epi8_mask(k0, two);
        const __mmask64 in2 = _mm512_cmpeq_epi8_mask(k2, two);
        const __mmask64 semi2 = _mm512_cmpeq_epi8_mask(k2, _mm512_set1_epi8(WF_TOK_SEMI));
        __m512i c = _mm512_mask_permutexvar_epi8(_mm512_permutex2var_epi8(own_a, k0, own_b), _mm512_movepi8_mask(k0), k0, own_c);
        // `)` by itself, joined with its successor
        c = _mm512_mask_add_epi8(c, _mm512_cmpeq_epi8_mask(r0, rp), WFS_JOIN(r0, r1), _mm512_set1_epi8(WFS_PUNCT));
        // `->` or `.` with a name
        c = _mm512_mask_add_epi8(c, _mm512_mask_cmpeq_epi8_mask(id1, r0, _mm512_set1_epi8(WFS_R_MEMB)), WFS_JOIN(r2, r3), _mm512_set1_epi8(WFS_MEMB));
        // leaves
        const __m512i j1 = WFS_JOIN(r1, r2);
        c = _mm512_mask_mov_epi8(c, id0, j1);
        c = _mm512_mask_add_epi8(c, in0, j1, _mm512_set1_epi8(WFS_INT));
        c = _mm512_mask_add_epi8(c, _mm512_mask_cmpeq_epi8_mask(id0 & id2, r1, _mm512_set1_epi8(WFS_R_MEMB)), WFS_JOIN(r3, r4), _mm512_set1_epi8(WFS_MEM));
        const __mmask64 set = _mm512_mask_cmpeq_epi8_mask(_mm512_mask_cmpeq_epi8_mask(id0 & (id2 | in2), r1, _mm512_set1_epi8(WFS_F_ASG)), r3, _mm512_set1_epi8(WFS_F_SEMI));
        c = _mm512_mask_mov_epi8(c, set & in2, _mm512_set1_epi8(WFS_SET_INT));
        c = _mm512_mask_mov_epi8(c, set & id2, _mm512_set1_epi8(WFS_SET_ID));
        // `(` before a type, or before a name that may be one
        const __mmask64 lp0 = _mm512_cmpeq_epi8_mask(k0, _mm512_set1_epi8(WF_TOK_LPAREN));
        const __m512i t1 = _mm512_mask_permutexvar_epi8(_mm512_permutex2var_epi8(ty_a, k1, ty_b), _mm512_movepi8_mask(k1), k1, ty_c);
        const __m512i t2 = _mm512_mask_permutexvar_epi8(_mm512_permutex2var_epi8(ty_a, k2, ty_b), _mm512_movepi8_mask(k2), k2, ty_c);
        c = _mm512_mask_mov_epi8(c, _mm512_mask_test_epi8_mask(lp0, t1, _mm512_set1_epi8(1)), _mm512_set1_epi8(WFS_LP_TY));
        c = _mm512_mask_mov_epi8(c, _mm512_mask_test_epi8_mask(lp0 & id1, t2, _mm512_set1_epi8(2)), _mm512_set1_epi8(WFS_LP_ID));
        // `return ;` and `return leaf ;`
        const __mmask64 ret0 = _mm512_cmpeq_epi8_mask(k0, _mm512_set1_epi8(WF_TOK_KW_RETURN));
        const __mmask64 leaf1 = id1 | _mm512_cmpeq_epi8_mask(k1, two) | _mm512_cmpeq_epi8_mask(k1, _mm512_set1_epi8(WF_TOK_CHAR));
        c = _mm512_mask_mov_epi8(c, ret0 & leaf1 & semi2, _mm512_set1_epi8(WFS_RET_LEAF));
        c = _mm512_mask_mov_epi8(c, _mm512_mask_cmpeq_epi8_mask(ret0, k1, _mm512_set1_epi8(WF_TOK_SEMI)), _mm512_set1_epi8(WFS_RET_SEMI));
        _mm512_storeu_si512(wf_shape + i, c);
    }
#undef WFS_RAW
#undef WFS_JOIN
}

// A slice of tokens ends at end, whose kind was `was` and is now WF_TOK_EOF. The shapes of the four tokens before it looked at `was`:
// they stay right where that token ends an expression anyway, else they are made again and the old ones kept for wf_shape_uncut.
static inline __attribute__((always_inline)) bool wf_shape_cut_moves(const uint8_t* kinds, uint8_t was)
{
    const uint64_t ends = (UINT64_C(1) << WF_TOK_EOF) | (UINT64_C(1) << WF_TOK_SEMI) | (UINT64_C(1) << WF_TOK_RPAREN) | (UINT64_C(1) << WF_TOK_RBRACKET) |
                          (UINT64_C(1) << WF_TOK_RBRACE) | (UINT64_C(1) << WF_TOK_COLON);
    return kinds == wf_shape_kinds && (was >= 64u || ((ends >> was) & 1u) == 0u);
}

static uint64_t wf_shape_cut(const uint8_t* kinds, uint32_t end, uint8_t was)
{
    uint64_t cut = 0u;
    if (wf_shape_cut_moves(kinds, was))
    {
        const uint32_t from = end > 4u ? end - 4u : 0u;
        memcpy(&cut, wf_shape + from, 8u);
        wf_shape_make(kinds, from, end + 1u);
    }
    return cut;
}

static void wf_shape_uncut(const uint8_t* kinds, uint32_t end, uint8_t was, uint64_t cut)
{
    if (wf_shape_cut_moves(kinds, was))
    {
        memcpy(wf_shape + (end > 4u ? end - 4u : 0u), &cut, 8u);
    }
}

BUSTER_WF_HOT_BE
static WfExprOut wf_eval_expr(WfEngine* eng, uint32_t p, uint32_t d_osp)
{
    WfExprOut result;
    if (BUSTER_UNLIKELY(eng->tok_kind != wf_shape_kinds || eng->expr_stk_top >= (BUSTER_WF_EXPR_STACK_CAP - 32u)))
    {
        result = wf_eval_expr_scan(eng, p, d_osp);
    }
    else
    {
        if (BUSTER_UNLIKELY(eng->mop_count >= BUSTER_WF_MOP_RING_CAP - 128u))
        {
            wf_flush_mops_cold(eng);
        }
        result = wfs_c_tab.opd[wf_shape[p]](p, eng, d_osp, 0u, 0u, eng->mop_count, BUSTER_WF_VAL_IMM | (2u << 8), &wfs_c_tab, 0u);
    }
    return result;
}

static void wf_shape_body(WfEngine* eng, const WfTile* tile, uint32_t p, uint32_t body_end)
{
    wf_shape_make(tile->kind, p, body_end + 1u);
    wf_shape_kinds = tile->kind;
    eng->ctrl[0].target_bdepth = 0u;
    eng->ctrl[0].kind = 0u;
    wfs_ctrl = UINT32_C(1) << 8;
    wfs_body_end = body_end;
    (void)wfs_next(p, eng, 0u, 0u, 0u, eng->mop_count, 0u, &wfs_stmt_tab, 0u);
    wf_shape_kinds = NULL;
}
