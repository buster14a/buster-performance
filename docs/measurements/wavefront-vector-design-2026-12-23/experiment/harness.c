// Throwaway: runs functions with masked accesses through the prototype's SSA builder, K-LiveDCE, K-Match, K-RA and checker, prints the
// records and writes them as assembly.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <buster/compiler/c_wavefront_opt_b2.h>
#include <buster/compiler/c_wavefront_opt_b2_soa.c>
#include <buster/compiler/c_wavefront_opt_b2_verify.c>
#include <buster/compiler/c_wavefront_opt_verify.c>
#include <buster/compiler/c_wavefront_opt_ir_text.c>
#define NONE BUSTER_WF_IR_VAL_NONE
static WfOptModule mod;
static WfOptSsaBuilder ssa;
static uint32_t E3(uint8_t op, uint8_t ty, uint32_t a, uint32_t b, uint32_t c, uint64_t imm, uint32_t meta) { return wf_opt_ssa_emit(&ssa, op, ty, 0u, a, b, c, imm, 0u, meta); }
static uint32_t K(uint8_t ty, uint64_t v) { return E3(WF_IR_OP_ICONST, ty, NONE, NONE, NONE, v, 0u); }
static uint32_t P(uint32_t p, uint64_t off) { return E3(WF_IR_OP_PTRADD, WF_IR_TY_PTR, p, K(WF_IR_TY_I64, off), NONE, 0u, 0u); }
static uint32_t L(uint8_t ty, uint32_t p, uint64_t off) { return E3(WF_IR_OP_LOAD, ty, P(p, off), NONE, NONE, 0u, 1u); }
static void St(uint32_t p, uint64_t off, uint32_t v) { (void)E3(WF_IR_OP_STORE, WF_IR_TY_VOID, P(p, off), v, NONE, 0u, 1u); }
static void VSt(uint32_t p, uint64_t off, uint32_t v, uint32_t m) { (void)E3(WF_IR_OP_VEC_STORE, WF_IR_TY_VOID, P(p, off), v, m, 0u, 0u); }
static void Scatter(uint32_t b, uint32_t i, uint32_t v, uint32_t m)
{
    const uint32_t off = ssa.call_arg_count;
    ssa.call_args[off] = b; ssa.call_args[off + 1u] = i; ssa.call_args[off + 2u] = v; ssa.call_args[off + 3u] = m;
    ssa.call_arg_count += 4u;
    (void)E3(WF_IR_OP_VEC_SCATTER, WF_IR_TY_VOID, NONE, NONE, NONE, wf_ir_aux_pack(off, 4u), 0u);
}
static uint32_t Var(uint8_t ty) { const uint32_t n = wf_ir_type_bytes(ty); return wf_opt_ssa_decl_local(&ssa, ty, false, false, n, n); }
static void W(uint32_t var, uint32_t v) { (void)wf_opt_ssa_write_var(&ssa, var, v, 0u, 0u); }
static uint32_t Rd(uint32_t var) { return wf_opt_ssa_read_var(&ssa, var, 0u, 0u); }
static uint32_t Icmp(uint32_t pred, uint32_t a, uint32_t b) { return E3(WF_IR_OP_ICMP, WF_IR_TY_I1, a, b, NONE, wf_ir_aux_pack(pred, 0u), 0u); }
static void Br(uint32_t bb) { (void)E3(WF_IR_OP_BR, WF_IR_TY_VOID, NONE, NONE, NONE, wf_ir_aux_pack(bb, 0u), 0u); }
static void CBr(uint32_t c, uint32_t t, uint32_t f) { (void)E3(WF_IR_OP_COND_BR, WF_IR_TY_VOID, c, t, f, 0u, 0u); }
static uint32_t Add(uint32_t a, uint32_t b) { return wf_opt_ssa_emit(&ssa, WF_IR_OP_ADD, WF_IR_TY_I64, BUSTER_WF_IR_F_WRAP, a, b, NONE, 0u, 0u, 0u); }
static void Ret(uint32_t v) { (void)E3(WF_IR_OP_RET, WF_IR_TY_VOID, v, NONE, NONE, 0u, 0u); }
#define T64 WF_IR_TY_I64
#define TZ WF_IR_TY_V512
#define TK WF_IR_TY_K16
#define TP WF_IR_TY_PTR
// The context's offsets, which driver.c has too.
enum { BASE = 0, FLAG = 8, IDXA = 64, IDXB = 128, VALA = 192, VALB = 256, MASKA = 320, MASKB = 322, G = 384, M = 512, MOUT = 576, GOUT = 640, Z = 1024, D = 5120, V = 5376, ZOUT = 8192, DOUT = 16384, VOUT = 16640 };

// Everything around the access is alive across it and used more often, so its own operands are the ones that K-RA spills.
static void around_in(uint32_t p, uint32_t* g, uint32_t ng, uint32_t* z, uint32_t nz, uint32_t* m, uint32_t nm)
{
    for (uint32_t i = 0u; i < ng; i += 1u) { g[i] = L(T64, p, G + 8u * i); }
    for (uint32_t i = 0u; i < nz; i += 1u) { z[i] = L(TZ, p, Z + 64u * i); }
    for (uint32_t i = 0u; i < nm; i += 1u) { m[i] = L(TK, p, M + 2u * i); }
}
static uint32_t around_out(uint32_t p, uint32_t* g, uint32_t ng, uint32_t* z, uint32_t nz, uint32_t* m, uint32_t nm)
{
    for (uint32_t i = 0u; i < nz; i += 1u) { VSt(p, ZOUT + 64u * i, z[i], m[i % nm]); }
    for (uint32_t i = 0u; i < nz; i += 1u) { VSt(p, ZOUT + 64u * i, z[i], m[(i + 3u) % nm]); }
    for (uint32_t i = 0u; i < nz; i += 1u) { VSt(p, ZOUT + 64u * i, z[i], m[(i + 5u) % nm]); }
    for (uint32_t i = 0u; i < nm; i += 1u) { St(p, MOUT + 2u * i, m[i]); }
    uint32_t s = g[0];
    for (uint32_t r = 0u; r < 3u; r += 1u) { for (uint32_t i = 1u; i < ng; i += 1u) { s = Add(s, g[i]); } }
    return s;
}
static uint32_t make(uint32_t which)
{
    static const char* const names[9] = { "scatter_spilled", "gather_spilled", "store_all_masks", "edge_cycles", "dead_gather", "mask_operands", "gather_last_use", "edge_borrow", "across_builtin" };
    uint32_t g[20], z[48], m[12];
    const uint8_t ptys[1] = { TP };
    const uint32_t sym = wf_opt_mod_add_sym(&mod, names[which], WF_IR_SYM_FUNC_DEF, T64);
    uint32_t fi = UINT32_MAX;
    if (!wf_opt_ssa_begin_func(&ssa, 16u, 4096u, 256u)) { exit(2); }
    uint32_t bb[5];
    for (uint32_t i = 0u; i < 5u; i += 1u) { bb[i] = wf_opt_ssa_new_block(&ssa); }
    wf_opt_ssa_set_block(&ssa, bb[0]);
    const uint32_t p = E3(WF_IR_OP_PARAM, TP, NONE, NONE, NONE, 0u, 0u);
    if (which <= 1u || which == 4u)
    {
        const uint32_t vb = Var(TP), vi = Var(TZ), vv = Var(TZ), vm = Var(TK);
        W(vb, L(TP, p, BASE)); W(vi, L(TZ, p, IDXA)); W(vv, L(TZ, p, VALA)); W(vm, L(TK, p, MASKA));
        around_in(p, g, 15u, z, 38u, m, 8u);
        CBr(Icmp(WF_IR_ICMP_NE, L(T64, p, FLAG), K(T64, 0u)), bb[1], bb[2]);
        wf_opt_ssa_set_block(&ssa, bb[1]);
        W(vi, L(TZ, p, IDXB)); W(vv, L(TZ, p, VALB)); W(vm, L(TK, p, MASKB));
        Br(bb[2]);
        wf_opt_ssa_set_block(&ssa, bb[2]); // the operands are phis here, by the builder's renaming
        if (which == 0u)
        {
            Scatter(Rd(vb), Rd(vi), Rd(vv), Rd(vm));
            Scatter(Rd(vb), Rd(vv), Rd(vi), Rd(vm)); // the same mask again: the first scatter must not have changed it
        }
        else
        {
            const uint32_t r = E3(WF_IR_OP_VEC_GATHER, TZ, Rd(vb), Rd(vi), Rd(vm), 0u, 0u);
            const uint32_t r2 = E3(WF_IR_OP_VEC_GATHER, TZ, Rd(vb), Rd(vv), Rd(vm), 0u, 0u);
            if (which == 1u) { const uint32_t all = K(TK, 0xFFFFu); VSt(p, GOUT, r2, all); VSt(p, GOUT + 64u, r, all); }
        }
        Ret(around_out(p, g, 15u, z, 38u, m, 8u));
    }
    else if (which == 2u || which == 5u)
    {
        const uint32_t vm = Var(TK);
        const uint32_t vk2 = Var(TK);
        const uint32_t val = L(TZ, p, VALA);
        const uint32_t valb = which == 5u ? L(TZ, p, VALB) : NONE;
        W(vm, L(TK, p, MASKA));
        if (which == 5u) { W(vk2, L(TK, p, MASKB)); }
        around_in(p, g, 15u, z, 38u, m, 9u);
        CBr(Icmp(WF_IR_ICMP_NE, L(T64, p, FLAG), K(T64, 0u)), bb[1], bb[2]);
        wf_opt_ssa_set_block(&ssa, bb[1]);
        W(vm, L(TK, p, MASKB));
        Br(bb[2]);
        wf_opt_ssa_set_block(&ssa, bb[2]);
        if (which == 2u) { VSt(p, GOUT, val, Rd(vm)); }
        else
        {
            // A masked compare and an `and` of masks: a mask read, masks read and a mask made, none of them in a register.
            const uint32_t c = E3(WF_IR_OP_VEC_CMP, TK, val, valb, Rd(vm), 0u, 0u);
            const uint32_t a = E3(WF_IR_OP_VEC_KAND, TK, c, Rd(vk2), NONE, 0u, 0u);
            St(p, MOUT + 24u, a);
            VSt(p, GOUT, val, c);
        }
        Ret(around_out(p, g, 15u, z, 38u, m, 9u));
    }
    else if (which == 8u)
    {
        // Wide values and masks alive across x86.sys, whose expansion uses zmm16 to zmm18 and k1 by number (wf_ke_x86_wide).
        for (uint32_t i = 0u; i < 6u; i += 1u) { z[i] = L(TZ, p, Z + 64u * i); }
        for (uint32_t i = 0u; i < 4u; i += 1u) { m[i] = L(TK, p, M + 2u * i); }
        (void)E3(WF_IR_OP_X86_SYS, WF_IR_TY_VOID, P(p, G), NONE, NONE, wf_ir_aux_pack(wf_ir_vec_pack(WF_X86_VPCMPUB, 0u), 0u), 0u);
        for (uint32_t i = 0u; i < 6u; i += 1u) { VSt(p, ZOUT + 64u * i, z[i], m[i % 4u]); }
        for (uint32_t i = 0u; i < 4u; i += 1u) { St(p, MOUT + 2u * i, m[i]); }
        Ret(K(T64, 0u));
        for (uint32_t i = 1u; i < 3u; i += 1u) { wf_opt_ssa_set_block(&ssa, bb[i]); (void)E3(WF_IR_OP_UNREACHABLE, WF_IR_TY_VOID, NONE, NONE, NONE, 0u, 0u); }
    }
    else if (which == 6u)
    {
        // Few values: the index is used for the last time by the gather, whose result must not take its register.
        const uint32_t ix = L(TZ, p, IDXA), b = L(TP, p, BASE), k = L(TK, p, MASKA);
        const uint32_t r = E3(WF_IR_OP_VEC_GATHER, TZ, b, ix, k, 0u, 0u);
        VSt(p, GOUT, r, K(TK, 0xFFFFu));
        Ret(K(T64, 0u));
        wf_opt_ssa_set_block(&ssa, bb[1]); (void)E3(WF_IR_OP_UNREACHABLE, WF_IR_TY_VOID, NONE, NONE, NONE, 0u, 0u);
        wf_opt_ssa_set_block(&ssa, bb[2]); (void)E3(WF_IR_OP_UNREACHABLE, WF_IR_TY_VOID, NONE, NONE, NONE, 0u, 0u);
    }
    else if (which == 7u)
    {
        // Wide values, used at each turn, hold every vector register, and four doubles turn round in slots.
        uint32_t vd[4];
        const uint32_t n = Var(T64);
        for (uint32_t i = 0u; i < 36u; i += 1u) { z[i] = L(TZ, p, Z + 64u * i); }
        const uint32_t k = L(TK, p, M);
        for (uint32_t i = 0u; i < 4u; i += 1u) { vd[i] = Var(WF_IR_TY_F64); W(vd[i], L(WF_IR_TY_F64, p, D + 8u * i)); }
        W(n, K(T64, 0u));
        Br(bb[1]);
        wf_opt_ssa_set_block(&ssa, bb[1]);
        CBr(Icmp(WF_IR_ICMP_SLT, Rd(n), L(T64, p, FLAG)), bb[2], bb[3]);
        wf_opt_ssa_set_block(&ssa, bb[2]);
        for (uint32_t r = 0u; r < 4u; r += 1u) { for (uint32_t i = 0u; i < 36u; i += 1u) { VSt(p, ZOUT + 64u * i, z[i], k); } }
        { uint32_t t0[4]; for (uint32_t i = 0u; i < 4u; i += 1u) { t0[i] = Rd(vd[i]); } for (uint32_t i = 0u; i < 4u; i += 1u) { W(vd[i], t0[(i + 1u) % 4u]); } }
        W(n, Add(Rd(n), K(T64, 1u)));
        Br(bb[1]);
        wf_opt_ssa_set_block(&ssa, bb[3]);
        for (uint32_t i = 0u; i < 4u; i += 1u) { St(p, DOUT + 8u * i, Rd(vd[i])); }
        Ret(Rd(n));
    }
    else
    {
        // A loop that turns 34 vectors, 9 masks, 18 doubles and 3 16-byte vectors round by one place.
        uint32_t vz[34], vk[9], vd[18], vv[3];
        const uint32_t n = Var(T64);
        for (uint32_t i = 0u; i < 34u; i += 1u) { vz[i] = Var(TZ); W(vz[i], L(TZ, p, Z + 64u * i)); }
        for (uint32_t i = 0u; i < 9u; i += 1u) { vk[i] = Var(TK); W(vk[i], L(TK, p, M + 2u * i)); }
        for (uint32_t i = 0u; i < 18u; i += 1u) { vd[i] = Var(WF_IR_TY_F64); W(vd[i], L(WF_IR_TY_F64, p, D + 8u * i)); }
        for (uint32_t i = 0u; i < 3u; i += 1u) { vv[i] = Var(WF_IR_TY_V128); W(vv[i], L(WF_IR_TY_V128, p, V + 16u * i)); }
        W(n, K(T64, 0u));
        Br(bb[1]);
        wf_opt_ssa_set_block(&ssa, bb[1]);
        CBr(Icmp(WF_IR_ICMP_SLT, Rd(n), L(T64, p, FLAG)), bb[2], bb[3]);
        wf_opt_ssa_set_block(&ssa, bb[2]);
#define TURN(a, c) { uint32_t t[40]; for (uint32_t i = 0u; i < (c); i += 1u) { t[i] = Rd(a[i]); } for (uint32_t i = 0u; i < (c); i += 1u) { W(a[i], t[(i + 1u) % (c)]); } }
        TURN(vz, 34u) TURN(vk, 9u) TURN(vd, 18u) TURN(vv, 3u)
        W(n, Add(Rd(n), K(T64, 1u)));
        Br(bb[1]);
        wf_opt_ssa_set_block(&ssa, bb[3]);
        for (uint32_t i = 0u; i < 34u; i += 1u) { VSt(p, ZOUT + 64u * i, Rd(vz[i]), Rd(vk[i % 9u])); }
        for (uint32_t i = 0u; i < 9u; i += 1u) { St(p, MOUT + 2u * i, Rd(vk[i])); }
        for (uint32_t i = 0u; i < 18u; i += 1u) { St(p, DOUT + 8u * i, Rd(vd[i])); }
        for (uint32_t i = 0u; i < 3u; i += 1u) { St(p, VOUT + 16u * i, Rd(vv[i])); }
        Ret(Rd(n));
    }
    for (uint32_t i = which == 3u || which == 7u ? 4u : 3u; i < 5u; i += 1u) { wf_opt_ssa_set_block(&ssa, bb[i]); (void)E3(WF_IR_OP_UNREACHABLE, WF_IR_TY_VOID, NONE, NONE, NONE, 0u, 0u); }
    if (!wf_opt_ssa_finalize(&ssa, &mod, sym, T64, 0u, 0u, ptys, NULL, 1u, &fi)) { fprintf(stderr, "finalize failed\n"); exit(2); }
    return fi;
}

// ---- assembly
static FILE* as;
static const char* reg(uint8_t r, uint32_t w)
{
    static const char* const q[16] = { "rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15" };
    static char buf[16][16]; static uint32_t at; char* const s = buf[at++ & 15u];
    if (r < 16u) { (void)snprintf(s, 16u, "%%%s", q[r]); if (w == 4u) { (void)snprintf(s, 16u, r < 8u ? "%%e%s" : "%%%sd", r < 8u ? q[r] + 1 : q[r]); } }
    else if (r < 48u) { (void)snprintf(s, 16u, "%%%cmm%u", w > 16u ? 'z' : 'x', r - 16u); }
    else { (void)snprintf(s, 16u, "%%k%u", r - 48u); }
    return s;
}
static const char* mem(const WfOptPhysMop* m, uint8_t base, uint8_t idx, uint32_t scale)
{
    static char s[96];
    if ((m->flags & BUSTER_WF_PMOP_F_MEM_FRAME) != 0u) { (void)snprintf(s, sizeof(s), "%d(%%%s)", m->disp, m->width > 16u ? "rsp" : "rbp"); }
    else if (idx == BUSTER_WF_B2_REG_NONE) { (void)snprintf(s, sizeof(s), "%d(%s)", m->disp, reg(base, 8u)); }
    else { (void)snprintf(s, sizeof(s), "%d(%s,%s,%u)", m->disp, reg(base, 8u), reg(idx, idx < 16u ? 8u : 64u), scale); }
    return s;
}
static void move(uint32_t w, uint8_t r, const char* at, bool store)
{
    const uint8_t rc = wf_b2_reg_rclass(r);
    const char* const op = rc == WF_B2_RC_K ? (w == 2u ? "kmovw" : "kmovq") : rc == WF_B2_RC_XMM ? (w == 64u ? "vmovdqu64" : w == 16u ? "movups" : "movsd") : (w == 4u ? "movl" : "movq");
    if (store) { fprintf(as, "    %s %s, %s\n", op, reg(r, w), at); } else { fprintf(as, "    %s %s, %s\n", op, at, reg(r, w)); }
}
static void one(const WfOptPhysMop* m)
{
    const uint32_t w = m->width;
    switch (m->op)
    {
        case WF_MOP2_NOP: break;
        case WF_MOP2_MOV_RR:
        {
            const uint8_t rc = wf_b2_reg_rclass(m->dst_reg);
            fprintf(as, "    %s %s, %s\n", rc == WF_B2_RC_K ? "kmovq" : rc == WF_B2_RC_GPR ? "movq" : w > 16u ? "vmovdqa64" : "movaps", reg(m->src0_reg, rc == WF_B2_RC_GPR ? 8u : w), reg(m->dst_reg, rc == WF_B2_RC_GPR ? 8u : w));
            break;
        }
        case WF_MOP2_XCHG_RR: fprintf(as, "    xchgq %s, %s\n", reg(m->src0_reg, 8u), reg(m->dst_reg, 8u)); break;
        case WF_MOP2_MOV_RI32:
            if (m->dst_reg >= 48u) { fprintf(as, "    .section .rodata\n1:  .quad %d\n    .text\n    kmovq 1b(%%rip), %s\n", m->disp, reg(m->dst_reg, 8u)); }
            else { fprintf(as, "    movq $%d, %s\n", m->disp, reg(m->dst_reg, 8u)); }
            break;
        case WF_MOP2_PARAM_IN: if ((m->flags & BUSTER_WF_PMOP_F_MEM_FRAME) != 0u) { fprintf(as, "    movq %%rdi, %d(%%rbp)\n", m->disp); } else { fprintf(as, "    movq %%rdi, %s\n", reg(m->dst_reg, 8u)); } break;
        case WF_MOP2_SPILL_STORE: move(w, m->src0_reg, mem(m, 0u, 0u, 0u), true); break;
        case WF_MOP2_RELOAD_LOAD: move(w, m->dst_reg, mem(m, 0u, 0u, 0u), false); break;
        case WF_MOP2_LOAD: move(w, m->dst_reg, mem(m, m->src0_reg, m->src1_reg, 1u << wf_b2_unpack_scale(m->cc_scale)), false); break;
        case WF_MOP2_STORE: move(w, m->idx_reg, mem(m, m->src0_reg, m->src1_reg, 1u << wf_b2_unpack_scale(m->cc_scale)), true); break;
        case WF_MOP2_LEA_SIB: fprintf(as, "    leaq %s, %s\n", mem(m, m->src0_reg, m->src1_reg, 1u << wf_b2_unpack_scale(m->cc_scale)), reg(m->dst_reg, 8u)); break;
        case WF_MOP2_ADD_RI: fprintf(as, "    addq $%d, %s\n", m->disp, reg(m->dst_reg, 8u)); break;
        case WF_MOP2_ADD_RR: case WF_MOP2_ADD_RM:
            if ((m->flags & BUSTER_WF_PMOP_F_HAS_MEM) != 0u) { fprintf(as, "    addq %s, %s\n", mem(m, m->src1_reg, m->idx_reg, 1u << wf_b2_unpack_scale(m->cc_scale)), reg(m->dst_reg, 8u)); }
            else { fprintf(as, "    addq %s, %s\n", reg(m->src1_reg, 8u), reg(m->dst_reg, 8u)); }
            break;
        case WF_MOP2_CMP_RM: fprintf(as, "    cmpq %s, %s\n", mem(m, m->src1_reg, m->idx_reg, 1u << wf_b2_unpack_scale(m->cc_scale)), reg(m->src0_reg, 8u)); break;
        case WF_MOP2_CMP_RR: if ((m->flags & BUSTER_WF_PMOP_F_HAS_MEM) != 0u) { fprintf(as, "    cmpq %s, %s\n", mem(m, 0u, 0u, 0u), reg(m->src0_reg, 8u)); } else { fprintf(as, "    cmpq %s, %s\n", reg(m->src1_reg, 8u), reg(m->src0_reg, 8u)); } break;
        case WF_MOP2_CMP_RI: if ((m->flags & BUSTER_WF_PMOP_F_HAS_MEM) != 0u) { fprintf(as, "    cmpq $%d, %s\n", m->imm32, mem(m, m->src0_reg, m->src1_reg, 1u << wf_b2_unpack_scale(m->cc_scale))); } else { fprintf(as, "    cmpq $%d, %s\n", m->disp, reg(m->src0_reg, 8u)); } break;
        case WF_MOP2_TEST_RR: fprintf(as, "    testq %s, %s\n", reg(m->src1_reg, 8u), reg(m->src0_reg, 8u)); break;
        case WF_MOP2_RET: if (m->src0_reg != 0u) { fprintf(as, "    movq %s, %%rax\n", reg(m->src0_reg, 8u)); } fprintf(as, "    movq %%rbp, %%rsp\n    popq %%rbp\n    popq %%r15\n    popq %%r14\n    popq %%r13\n    popq %%r12\n    popq %%rbx\n    retq\n"); break;
        case WF_MOP2_UD2: fprintf(as, "    ud2\n"); break;
        case WF_MOP2_V_STORE: fprintf(as, "    vmovdqu32 %s, %s {%s}\n", reg(m->src1_reg, w), mem(m, m->src0_reg, BUSTER_WF_B2_REG_NONE, 1u), reg(m->idx_reg, w)); break;
        case WF_MOP2_V_MASK:
            if ((m->flags & BUSTER_WF_PMOP_F_MEM_FRAME) != 0u) { fprintf(as, "    kmovw %d(%%rbp), %%k7\n", m->disp); }
            else if ((m->flags & BUSTER_WF_PMOP_F_HAS_IMM) != 0u) { fprintf(as, "    .section .rodata\n1:  .quad %d\n    .text\n    kmovw 1b(%%rip), %%k7\n", m->disp); }
            else { fprintf(as, "    kmovw %s, %%k7\n", reg(m->src0_reg, 2u)); }
            break;
        case WF_MOP2_V_GATHER: fprintf(as, "    vpxord %s, %s, %s\n    vpgatherdd %s, %s {%%k7}\n", reg(m->dst_reg, w), reg(m->dst_reg, w), reg(m->dst_reg, w), mem(m, m->src0_reg, m->src1_reg, 4u), reg(m->dst_reg, w)); break;
        case WF_MOP2_V_SCATTER: fprintf(as, "    vpscatterdd %s, %s {%%k7}\n", reg(m->idx_reg, w), mem(m, m->src0_reg, m->src1_reg, 4u)); break;
        case WF_MOP2_X86_SYS:
            // Every register that a call may change gets something else in it.
            for (uint32_t r = 0u; r < 32u; r += 1u) { fprintf(as, "    vpternlogd $255, %%zmm%u, %%zmm%u, %%zmm%u\n", r, r, r); }
            for (uint32_t r = 0u; r < 8u; r += 1u) { fprintf(as, "    kxnorq %%k%u, %%k%u, %%k%u\n", r, r, r); }
            fprintf(as, "    movq $-1, %%rax\n    movq $-1, %%rcx\n    movq $-1, %%rdx\n    movq $-1, %%rsi\n    movq $-1, %%rdi\n    movq $-1, %%r8\n    movq $-1, %%r9\n    movq $-1, %%r10\n    movq $-1, %%r11\n");
            break;
        case WF_MOP2_V_CMP: fprintf(as, "    vpcmpgtd %s, %s, %s {%s}\n", reg(m->src0_reg, 64u), reg(m->src1_reg, 64u), reg(m->dst_reg, 2u), reg(m->idx_reg, 2u)); break;
        case WF_MOP2_V_KAND: fprintf(as, "    kandw %s, %s, %s\n", reg(m->src1_reg, 2u), reg(m->src0_reg, 2u), reg(m->dst_reg, 2u)); break;
        default: fprintf(stderr, "no assembly for op %u\n", m->op); exit(3);
    }
}
static void run(const WfOptPhysMop* m, uint32_t n) { for (uint32_t i = 0u; i < n; i += 1u) { one(&m[i]); } }
static const char* name_of(const WfOptPhysMop* m)
{
    static const char* const v[6] = { "V_STORE", "V_GATHER", "V_SCATTER", "V_MASK", "V_CMP", "V_KAND" };
    return m->op >= 192u ? v[m->op - 192u] : m->op == WF_MOP2_SPILL_STORE ? "save/spill" : m->op == WF_MOP2_RELOAD_LOAD ? "reload" : m->op == WF_MOP2_MOV_RR ? "move" : m->op == WF_MOP2_LOAD ? "LOAD" : "other";
}
static void write_fn(const WfOptFunc* fn, const WfOptB2FuncOut* o, const char* name)
{
    fprintf(as, "    .text\n    .globl %s\n    .p2align 4\n%s:\n    pushq %%rbx\n    pushq %%r12\n    pushq %%r13\n    pushq %%r14\n    pushq %%r15\n    pushq %%rbp\n    movq %%rsp, %%rbp\n", name, name);
    fprintf(as, "    subq $%u, %%rsp\n    andq $-64, %%rsp\n", ((o->frame_bytes + 15u) & ~15u) + 64u * o->wide_frame_slots);
    for (uint32_t ri = 0u; ri < o->rpo_count; ri += 1u)
    {
        const uint32_t b = o->rpo_order[ri];
        const WfOptBlock* const blk = &fn->blocks[b];
        const WfOptPhysMop* const m = o->pmops + o->bb_pmop_off[b];
        const uint32_t n = o->bb_pmop_cnt[b];
        fprintf(as, ".L%s_%u:\n", name, b);
        const WfOptPhysMop last = m[n - 1u];
        const bool branches = last.op == WF_MOP2_JMP || last.op == WF_MOP2_JCC;
        run(m, n - (branches ? 1u : 0u));
        if (last.op == WF_MOP2_JCC)
        {
            static const char* const cc[16] = { "o", "no", "b", "ae", "e", "ne", "be", "a", "s", "ns", "p", "np", "l", "ge", "le", "g" };
            fprintf(as, "    j%s .L%s_e%u\n", cc[wf_b2_unpack_cc(last.cc_scale)], name, blk->succ_off);
            run(o->edge_mops + o->edge_mop_off[blk->succ_off + 1u], o->edge_mop_cnt[blk->succ_off + 1u]);
            fprintf(as, "    jmp .L%s_%u\n.L%s_e%u:\n", name, fn->succs[blk->succ_off + 1u], name, blk->succ_off);
        }
        if (branches)
        {
            run(o->edge_mops + o->edge_mop_off[blk->succ_off], o->edge_mop_cnt[blk->succ_off]);
            fprintf(as, "    jmp .L%s_%u\n", name, fn->succs[blk->succ_off]);
        }
    }
}
int main(int argc, char** argv)
{
    WfOptIrArena vs; WfOptB2Work work; WfOptSoAModule sm;
    as = fopen(argc > 1 ? argv[1] : "/dev/null", "w");
    if (as == NULL || !wf_opt_mod_init(&mod, UINT64_C(64) << 20) || !wf_opt_ssa_init(&ssa, UINT64_C(64) << 20) || !wf_opt_ir_arena_init(&vs, UINT64_C(64) << 20) || !wf_b2_work_init(&work, UINT64_C(256) << 20)) { return 2; }
    work.isa = 0u;
    int bad = 0;
    for (uint32_t which = 0u; which < 9u; which += 1u) { (void)make(which); }
    if (!wf_b2_soa_build_from_mod(&mod, &sm, UINT64_C(64) << 20)) { return 2; }
    for (uint32_t fi = 0u; fi < mod.func_count; fi += 1u)
    {
        const WfOptFunc* const fn = &mod.funcs[fi];
        const char* const name = mod.str_pool + mod.syms[fn->sym_id].name_off;
        const uint32_t name_len = mod.syms[fn->sym_id].name_len;
        char nm[64]; (void)snprintf(nm, sizeof(nm), "%.*s", (int)name_len, name);
        const WfOptVerifyResult vr = wf_opt_verify_func(&vs, &mod, fi);
        WfOptB2FuncOut o; memset(&o, 0, sizeof(o));
        WfOptB2VerifyErr err; memset(&err, 0, sizeof(err)); err.ok = true;
        const bool built = vr.ok && wf_b2_soa_run_func(&work, &sm.funcs[fi], fi, WF_B2_K_ALL, true, &o);
        const bool good = built && wf_b2_verify_live_dce(&vs, fn, fi, &o, &err) && wf_b2_verify_match(&vs, fn, fi, &o, &err) && wf_b2_verify_ra(&vs, fn, fi, &o, &err);
        uint32_t gathers = 0u;
        for (uint32_t i = 0u; i < fn->inst_count && built; i += 1u) { gathers += fn->insts[i].op == WF_IR_OP_VEC_GATHER && wf_b2_bit_get(o.live_bits, i) ? 1u : 0u; }
        printf("%-16s IR %s; checker %s%s%s; rows %u, live %u, live gathers %u; slots %u of 16 and %u of 64 bytes, %u with emergency ones; masks %s\n", nm, vr.ok ? "ok" : vr.msg, good ? "ok" : "REFUSES: ", good ? "" : err.stage, good ? "" : err.msg,
               fn->inst_count, o.live_inst_count, gathers, o.spill_slot_count, o.wide_slot_count, o.wide_frame_slots, wf_proto.k_alloc == 0x7Eu ? "k1-k6" : "k1-k7");
        bad |= good ? 0 : 1;
        for (uint32_t i = 0u; argc > 2 && i < fn->inst_count; i += 1u)
        {
            if (fn->insts[i].op == WF_IR_OP_VEC_SCATTER)
            {
                printf("    row %u: vec.scatter (", i);
                for (uint32_t k = 0u; k < 4u; k += 1u) { const uint32_t v = fn->call_args[wf_ir_aux_lo(fn->aux[i].imm_u64) + k]; printf("%s%%%u:%s", k ? ", " : "", v, v < fn->inst_count ? wf_ir_op_names[fn->insts[v].op] : "?"); }
                printf(")\n");
            }
        }
        if (built)
        {
            // The records around each access, for the first two functions with one in the join block.
            for (uint32_t i = 0u; argc > 2 && good && i < o.pmop_count; i += 1u)
            {
                const uint8_t op = o.pmops[i].op;
                const uint32_t vm = o.pcerts[i].vmop;
                const bool shown = op == WF_MOP2_V_MASK || op == WF_MOP2_V_GATHER || op == WF_MOP2_V_SCATTER || op == WF_MOP2_V_CMP || op == WF_MOP2_V_KAND || (op == WF_MOP2_V_STORE && fi == 2u && i > 0u && o.pmops[i - 1u].op == WF_MOP2_RELOAD_LOAD && o.pmops[i].idx_reg == o.pmops[i - 1u].dst_reg);
                if (shown && vm != BUSTER_WF_B2_VMOP_NONE)
                {
                    uint32_t lo = i; while (lo > 0u && o.pcerts[lo - 1u].vmop == BUSTER_WF_B2_VMOP_NONE) { lo -= 1u; }
                    uint32_t hi = i; while (hi + 1u < o.pmop_count && o.pcerts[hi + 1u].vmop == BUSTER_WF_B2_VMOP_NONE && op != WF_MOP2_V_MASK) { hi += 1u; }
                    for (uint32_t k = op == WF_MOP2_V_MASK ? i : lo; k <= hi; k += 1u)
                    {
                        FILE* const keep = as; as = stdout;
                        printf("    %-10s position %-5d", name_of(&o.pmops[k]), o.pcerts[k].vmop == BUSTER_WF_B2_VMOP_NONE ? -1 : (int)(2u * o.pcerts[k].vmop + 2u));
                        one(&o.pmops[k]); as = keep;
                    }
                }
            }
            write_fn(fn, &o, nm);
        }
    }
    fprintf(as, "    .section .note.GNU-stack,\"\",@progbits\n");
    fclose(as);
    return bad;
}
