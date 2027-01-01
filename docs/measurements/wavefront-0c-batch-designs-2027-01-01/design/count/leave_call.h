// Calls that leave. Their arguments are values already; what today's functions do with one behind its evaluation goes into the argument's own row, and the rest into the call's.
// The bodies are those of wf_eval_call_reg_warm, wf_call_reg_eval_nl, wf_eval_call_var_leaf_cold and wf_emit_call_full_cold without the evaluation in between.
typedef struct { uint64_t v; uint32_t tok, h, end; uint8_t k; bool plain; } Arg; // k: the token's kind if the argument is one token and at hand
enum { LV_MAXARG = 64 };
static Arg LA[LV_MAXARG]; static uint64_t lv_paths[8], lv_over, lv_inl; static uint16_t lv_grp[MAXN + PAD]; static uint32_t lv_ng;
AI Rec* lv_rec(uint32_t h, uint32_t g) { return (Rec*)(KR + kcb[h >> 6][g] + 16 * (uint32_t)_mm_popcnt_u64(_bzhi_u64(kmb[h >> 6][g], h & 63))); }
// The argument's kernel comes last: it finds the row of nobody there.
AI void lv_take(uint32_t h) { lv_rec(h, G_ARG)->row = 0; }
AI void lv_clear(uint32_t h) { lv_take(h); _mm256_storeu_si256((__m256i*)rows[rowi[h]], _mm256_setzero_si256()); }
static void lv_args_put(uint32_t h) { lv_take(h); lv_put(rowi[h], 0); }
static uint32_t lv_gather(uint32_t paren)
{
    uint32_t n = 0;
    if (K[paren + 1] != 17)
    {
        const uint32_t g = cgrp[paren], a = GF[g], z = GF[g + 1];
        for (uint32_t j = a; j < z && n < LV_MAXARG; j += 1)
        {
            Arg* p = &LA[n++]; const uint32_t i = AO[j], t = vtok[i]; const bool comp = (AL[j] & 128) != 0;
            *p = (Arg){ val[i], t, AH[j], AF[j], K[t], !comp }; if (AR[j] == C_ARGN) p->h = MH[j];
            if (AR[j] != C_ARGN) lv_clear(AH[j]);
            if (MH[j] != 0) lv_clear(MH[j]);
        }
    }
    return n;
}
#define ISSTR(v) (((uint32_t)(v) & 0xff) == 0x30)
AI void lv_str(uint8_t reg) { wf_em_raw(E, WF_MOP_LEA_RIP | (3u << 6) | ((uint32_t)reg << 8) | (1u << 16) | (BUSTER_WF_MOP_FLAG_RELOC << 20), LV_OWN); }
AI uint64_t lv_value(const Arg* p, uint8_t reg) { if (ISSTR(p->v)) { if (p->k == WF_TOK_FLOAT) return wf_leaf_slow(E, p->tok, reg); if (p->k != WF_TOK_STR) reg = wf_sreg[0]; /* `(char*)"s"`: of an operator, not the argument itself */ lv_str(reg); return wf_val_pack(reg, 0, wf_ty_ptr(wf_ty_scalar(0, false), 0), 0); } return p->v; }
static uint64_t lv_result(uint32_t rty, uint8_t dst)
{
    if (wf_ty_is_narrow_int(rty)) wf_emit_call_ret_narrow_cold(E, rty, dst); else if (dst != WF_REG_RAX) wf_em_rr(E, WF_MOP_MOV_RR | (3u << 6), dst, WF_REG_RAX);
    return wf_val_pack(dst, 0, rty, 0);
}
static void lv_call_op(uint32_t id) { uint32_t s = E->ident_sym_idx[id]; if (s == 0) s = wf_intern_undef_sym_cold(E, id); wf_em_raw(E, WF_MOP_CALL_REL32 | (3u << 6) | (BUSTER_WF_MOP_FLAG_RELOC << 20), s); }
// By the signature's plan: what wf_eval_call_reg_warm does.
static __attribute__((noinline)) bool lv_plan(uint32_t id, uint64_t fb, uint32_t n, uint8_t dst, uint64_t* out_)
{
    const uint32_t si = wf_bind_fn_sig(fb), rty = wf_val_type(fb); WfFnSig* const sig = si != 0 && si <= E->fn_sig_count ? &E->fn_sigs[si] : NULL;
    const bool ret_st = (rty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PTR_MASK | BUSTER_WF_TY_ARRAY)) == BUSTER_WF_TY_STRUCT;
    if (sig == NULL || wf_ty_is_bool(rty) || wf_ty_is_ldouble(rty) || wf_ty_is_i128(rty)) return false;
    const uint8_t ps = sig->abi_meta & BUSTER_WF_SIG_META_PLAN_MASK;
    if (!(ps == BUSTER_WF_SIG_META_PLAN_OK || (ps == 0 && wf_fn_sig_build_plan_cold(E, sig, rty)))) return false;
    const uint32_t np = sig->nparams; if (np != n) return false;
    const uint16_t* const parg = sig->plan_arg; const uint32_t n_fp = (uint32_t)((sig->abi_meta >> BUSTER_WF_SIG_META_NFP_SHIFT) & 15u);
    WfVal a_val[BUSTER_WF_SIG_PLAN_MAX_PARAMS]; int32_t a_slot[BUSTER_WF_SIG_PLAN_MAX_PARAMS]; uint8_t a_mode[BUSTER_WF_SIG_PLAN_MAX_PARAMS];
    uint32_t nl = 0xff, nlh = 0; bool multi = false;
    for (uint32_t a = 0; a < n; a += 1)
    {
        const Arg* p = &LA[a]; const uint16_t pa = parg[a]; const uint32_t pk = pa & 15, pty = wf_fn_sig_param_type(E, sig, a);
        if (p->plain)
        {
            bool ok = false; const uint64_t lv = p->v;
            if (ISSTR(lv) || (lv & 0x20) != 0) { if (p->k != WF_TOK_IDENT) ok = wf_call_reg_leaf_special_cold(E, p->k, p->tok, pk, pty, &a_val[a], &a_mode[a]); else if (pk == 13 && (wf_ty_size_log2(pty) >= 2 || pty == wf_val_type(lv))) { a_val[a] = lv; a_mode[a] = wf_ty_size_log2(pty) == 3 && wf_ty_size_log2(wf_val_type(lv)) < 3 ? 2 : 1; ok = true; } }
            else
            {
                const uint32_t raw = wf_val_type(lv);
                if (pk == 13) { const uint32_t rm = (raw & BUSTER_WF_TY_PTR_MASK) != 0 ? BUSTER_WF_TY_ARRAY : ~7u; if ((raw & rm) == 0 && (wf_ty_size_log2(pty) >= 2 || pty == raw)) { a_val[a] = lv; a_mode[a] = wf_ty_size_log2(pty) == 3 && wf_ty_size_log2(raw) < 3 ? 2 : 1; ok = true; } }
                else if (raw == pty && wf_val_is_stack(lv)) { a_slot[a] = wf_val_disp(lv); a_mode[a] = pk <= 12 ? (pk == WF_SYSV_EMPTY ? 0 : 7) : 5; ok = true; }
            }
            if (ok) continue;
        }
        if (nl != 0xff) { wf_call_reg_spill_prev_nl_cold(E, sig, nl, a_slot, a_mode); if (E->mop_count != 0) { lv_take(nlh); for (uint32_t z = 0; z < E->mop_count; z += 1) E->mops[E->mop_count + z] = E->mops[z]; const uint32_t add = E->mop_count; uint32_t have = 0; uint64_t old[4]; for (uint32_t z = 0; z < 4; z += 1) if (rows[rowi[nlh]][z] != 0) old[have++] = rows[rowi[nlh]][z]; if ((old[0] & 0xff) == LV_MARK && have == 1) { const uint32_t k = (uint32_t)(old[0] >> 8) & 0xffffff; memmove(E->mops + k, E->mops + add, 8 * add); memcpy(E->mops, side + (old[0] >> 32), 8 * k); E->mop_count = k + add; } else { memmove(E->mops + have, E->mops + add, 8 * add); memcpy(E->mops, old, 8 * have); E->mop_count = have + add; } lv_put(rowi[nlh], 0); } nl = 0xff; multi = true; }
        const bool last = a + 1 == n; const uint8_t ed = pk == 13 && !multi ? wf_arg_regs[(pa >> 4) & 7] : WF_REG_RAX;
        WfVal av = lv_value(p, ed);
        if (pk == 13)
        {
            const uint32_t aty = wf_ty_strip_bitfield(wf_val_type(av)), plog = wf_ty_size_log2(pty); const bool w64 = plog == 3 && (aty & BUSTER_WF_TY_ARRAY) == 0 && wf_ty_size_log2(aty) < 3;
            const bool slow = (aty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PTR_MASK | BUSTER_WF_TY_ARRAY)) == BUSTER_WF_TY_STRUCT || (aty & (BUSTER_WF_TY_VOID | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_VOID || wf_ty_is_float(aty) || (aty & BUSTER_WF_TY_I128) != 0 || wf_ty_is_ldouble(aty) ||
                              (plog < 2 && (pty != aty || (av & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) == 0)) || (w64 && wf_val_is_imm(av) && (aty & BUSTER_WF_TY_UNSIGNED) == 0);
            if (slow) wf_call_reg_coerce_gp_slow_cold(E, av, pty, aty, ed); else wf_load_widen_warm(E, av, ed, w64);
            if (!multi) { a_mode[a] = 0; nl = a; nlh = p->h; }
            else if (last) { const uint8_t r = wf_arg_regs[(pa >> 4) & 7]; if (ed != r) wf_em_rr(E, WF_MOP_MOV_RR | (3u << 6), r, ed); a_mode[a] = 0; }
            else { (void)wf_frame_sub(E, 8); a_slot[a] = E->fn_next_slot; wf_em_d(E, WF_MOP_STORE_DISP | (3u << 6), ed, WF_REG_RBP, a_slot[a]); a_mode[a] = 4; }
        }
        else { nl = wf_call_reg_eval_non_gp_cold(E, pa, pty, av, multi, last, a, nl, a_slot, a_mode); nlh = p->h; }
        if (p->plain && MH[0] != 0) { }
        lv_args_put(p->h);
    }
    for (uint32_t a = 0; a < n; a += 1)
    {
        const uint8_t mode = a_mode[a]; if (mode == 0) continue;
        const uint16_t pa = parg[a]; const uint8_t gp0 = (uint8_t)((pa >> 4) & 7);
        if (mode <= 2)
        {
            const WfVal lv = a_val[a];
            if (mode == 2 && wf_val_is_imm(lv) && (wf_val_type(lv) & BUSTER_WF_TY_UNSIGNED) == 0) wf_em_d(E, WF_MOP_MOV_RI32 | (3u << 6), wf_arg_regs[gp0], 0, wf_val_disp(lv)); else wf_load_widen_warm(E, lv, wf_arg_regs[gp0], mode == 2);
        }
        else if (mode == 3) lv_str(wf_arg_regs[gp0]);
        else if (mode == 4) wf_em_d(E, WF_MOP_LOAD_DISP | (3u << 6), wf_arg_regs[gp0], WF_REG_RBP, a_slot[a]);
        else if (mode == 7 && ((pa & 15) == WF_SYSV_INT || (pa & 15) == WF_SYSV_INT_INT))
        {
            wf_em_d(E, WF_MOP_LOAD_DISP | (3u << 6), wf_arg_regs[gp0], WF_REG_RBP, a_slot[a]); if ((pa & 15) == WF_SYSV_INT_INT) wf_em_d(E, WF_MOP_LOAD_DISP | (3u << 6), wf_arg_regs[gp0 + 1], WF_REG_RBP, a_slot[a] + 8);
        }
        else wf_call_reg_emit_rare_arg_cold(E, mode, pa, &a_val[a], &a_slot[a]);
    }
    if (n_fp != 0) wf_em_d(E, WF_MOP_MOV_RI32 | (2u << 6), WF_REG_RAX, 0, (int32_t)n_fp);
    lv_call_op(id);
    const uint32_t rc = sig->ret_plan & 15u, rs = (uint32_t)(sig->ret_plan >> 4);
    if (ret_st && (rc == WF_SYSV_INT || rc == WF_SYSV_INT_INT))
    {
        const int32_t slot = wf_call_reg_alloc_ret_slot_cold(E, rs);
        wf_em_d(E, WF_MOP_STORE_DISP | (3u << 6), WF_REG_RAX, WF_REG_RBP, slot); if (rc == WF_SYSV_INT_INT) wf_em_d(E, WF_MOP_STORE_DISP | (3u << 6), WF_REG_RDX, WF_REG_RBP, slot + 8);
        *out_ = wf_val_pack(WF_REG_RBP, BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_STACK, rty, slot);
    }
    else if (ret_st || wf_ty_is_float(rty)) *out_ = wf_call_reg_emit_ret_special_cold(E, rty, ret_st, rc, rs, dst);
    else *out_ = lv_result(rty, dst);
    return true;
}
// A variadic function with plain arguments only.
static bool lv_var(uint32_t id, uint64_t fb, uint32_t n, uint8_t dst, uint64_t* out_)
{
    bool ok = n <= 6; for (uint32_t a = 0; ok && a < n; a += 1) { const uint32_t ty = wf_val_type(LA[a].v), rm = (ty & BUSTER_WF_TY_PTR_MASK) != 0 ? BUSTER_WF_TY_ARRAY : ~7u; ok = LA[a].plain && (ISSTR(LA[a].v) ? LA[a].k == WF_TOK_STR : (ty & rm) == 0); }
    if (!ok) return false;
    const uint32_t p64 = wf_bind_fn_p64_mask(fb);
    for (uint32_t a = 0; a < n; a += 1) if (ISSTR(LA[a].v)) lv_str(wf_arg_regs[a]); else wf_load_widen_warm(E, LA[a].v, wf_arg_regs[a], ((p64 >> a) & 1) != 0);
    wf_em_d(E, WF_MOP_MOV_RI32 | (2u << 6), WF_REG_RAX, 0, 0); lv_call_op(id);
    if (dst != WF_REG_RAX) wf_em_rr(E, WF_MOP_MOV_RR | (3u << 6), dst, WF_REG_RAX);
    *out_ = wf_val_pack(dst, 0, wf_val_type(fb), 0); return true;
}
#include "leave_full.h"
static __attribute__((noinline)) uint64_t lv_call(const Rec* q)
{
    const uint32_t ct = vtok[q->L], paren = q->O; const uint64_t l = K[ct] == 1 && (rv[ct] & 0x8f) == WF_SYM_FUNC ? rv[ct] : val[q->L], fb0 = K[ct] == 1 ? E->binds[D[ct]] : 0; uint8_t dst = (uint8_t)q->RW & 15;
    const bool direct = (l & 0x8f) == WF_SYM_FUNC && K[ct] == 1; const uint32_t id = D[ct]; uint64_t out_ = 0; uint64_t fb = direct && (fb0 & 15) == WF_SYM_FUNC ? fb0 : l;
    if (!direct && dst == WF_REG_RAX && paren != ct + 1u) dst = wf_sreg[0]; // what an expression names is called from the first register
    if (dst != WF_REG_RAX) lv_over += 1;
    if (l == 0) { lv_open[G_CALL] += 1; }
    else if (!direct) { const uint32_t n = lv_gather(paren); lv_paths[4] += 1; out_ = lv_full(0, 0, l, true, n, dst); }
    else if ((fb & (BUSTER_WF_FUNC_ALWAYS_INLINE_BIT | BUSTER_WF_VAL_FAST_LOCAL)) == BUSTER_WF_FUNC_ALWAYS_INLINE_BIT) { lv_inl += 1; lv_open[G_CALL] += 1; out_ = (l & 0xffffff00ull) | dst; }
    else
    {
        if (((fb >> 32) & 1) != 0 && E->fn_proto_idx[id] != 0) { wf_materialize_fn_proto_cold(E, id); fb = E->binds[id]; }
        const uint32_t rty = wf_val_type(fb); bool many = false; for (uint32_t j = 0; j < nsix; j += 1) many |= six[j] == paren;
        if (many) { const uint32_t n = lv_gather(paren); lv_paths[3] += 1; out_ = lv_full(id, fb, 0, false, n, dst); }
        else if (((fb >> 32) & 1) == 0) // its arguments stay with their kernel
        {
            lv_paths[0] += 1; lv_call_op(id);
            out_ = (rty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_STRUCT ? wf_call_ret_struct_warm(E, rty) : lv_result(rty, dst);
        }
        else
        {
            const uint32_t n = lv_gather(paren);
            if (((fb >> 55) & 1) != 0 ? lv_var(id, fb, n, dst, &out_) : lv_plan(id, fb, n, dst, &out_)) lv_paths[1 + ((fb >> 55) & 1)] += 1;
            else { lv_paths[3] += 1; out_ = lv_full(id, fb, 0, false, n, dst); }
        }
    }
    lv_put(q->row, 0);
    return out_;
}
static void lv_sizeof(const Rec* q) { const uint32_t a = (S0[q->O + 1] & 0xfff) + 1; for (uint32_t r = a; r < q->row; r += 1) _mm256_storeu_si256((__m256i*)rows[r], _mm256_setzero_si256()); }
