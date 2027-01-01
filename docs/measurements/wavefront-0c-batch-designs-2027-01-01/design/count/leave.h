// The handover: an operator that its kernel leaves (a bit in esc) is lowered by today's function for it, with its operands' values.
// Its micro-ops go into its own row, more than four into a side buffer that the row names, and its value goes on into the later rounds.
#pragma once
#include <dlfcn.h>
#include <signal.h>
static bool lv_debug; static void lv_crash(int s); static uint64_t lv_first[MAXN + PAD];
static WfEngine* E; static uint8_t slot_of[16];
enum { LV_MARK = 0xff, LV_OWN = 0x51070000 }; // what a row's first word says when its micro-ops are in the side buffer; a place in the frame that only the frame's pass knows
static uint32_t lv_maxc; static bool lv_timed; static Pc lv_t[32]; // KINDT=1: what each kind takes, the reading of the counters apart
static int lv_pk = -1; // PKIND=g: samples only that kind
#define LVT(g, call) do { if (lv_pk == (int)(g)) { pctl_say("enable\n", 7); call; pctl_say("disable\n", 8); } else if (lv_timed) { const Pc t_ = pc_now(); call; pc_add(&lv_t[g], t_, pc_now()); } else call; } while (0)
static uint64_t side[1u << 18]; static uint32_t nside, nmarked;
static uint64_t lv_n[G_N], lv_open[G_N], lv_big; static bool leaving;
static WfTile LT; static uint32_t n_tok;
static void lv_open_engine(const Wfr* w, const char* lib, const char* args)
{
    // ARGS: a file with one argument a line.
    static char buf[1u << 16]; static char* av[256]; int ac = 0; av[ac++] = (char*)"cc";
    FILE* f = fopen(args, "r"); if (f == NULL) { perror(args); exit(2); } const size_t n = fread(buf, 1, sizeof buf - 1, f); fclose(f); buf[n] = 0;
    for (char* s = strtok(buf, "\n"); s != NULL; s = strtok(NULL, "\n")) av[ac++] = s;
    void* h = dlopen(lib, RTLD_NOW | RTLD_LOCAL); if (h == NULL) { fprintf(stderr, "%s\n", dlerror()); exit(2); }
    E = ((WfEngine* (*)(int, char**))dlsym(h, "leave_engine"))(ac, av);
    {
        // The places of the strings are this engine's: the recording has those of another process.
        uint32_t n_; const uint32_t* p = ((const uint32_t* (*)(uint32_t*))dlsym(h, "leave_strings"))(&n_); uint32_t g = 0, got = 0, bad = 0;
        for (uint32_t i = 0; i + 3 <= n_; i += 3 + p[i + 2])
        {
            uint32_t z = g; while (z < w->h.n_funcs && (w->f[z].fn_id != p[i] || w->f[z].tok_count != p[i + 1])) z += 1;
            if (z == w->h.n_funcs) continue;
            g = z + 1; got += 1; uint32_t k = 0; Tok* t = (Tok*)w->t + w->f[z].tok_start;
            for (uint32_t j = 0; j < w->f[z].tok_count; j += 1) if (t[j].kind == 3) { if (k < p[i + 2]) t[j].data = p[i + 3 + k]; k += 1; }
            bad += k != p[i + 2];
        }
        printf("strings of %u of %u functions, other numbers of them in %u\n", got, w->h.n_funcs, bad);
    }
    memset(slot_of, 7, sizeof slot_of); for (uint32_t i = 0; i < 8; i += 1) slot_of[wf_sreg[i]] = (uint8_t)i;
    leaving = true; further = true; lv_timed = getenv("KINDT") != NULL; if (getenv("PKIND") != NULL) lv_pk = atoi(getenv("PKIND")); lv_debug = getenv("LVDEBUG") != NULL; if (lv_debug) { signal(SIGSEGV, lv_crash); signal(SIGILL, lv_crash); signal(SIGTRAP, lv_crash); signal(SIGALRM, lv_crash); alarm(6); }
}
static uint64_t lv_same, lv_diff;
static void lv_check(uint32_t n) // the engine must number names and types as the one that made the recording did
{
    for (uint32_t i = 1; i < nval; i += 1) { const uint32_t t = vtok[i]; const uint64_t v = val[i]; if (K[t] != 1 || (v & 0xf0) != 0 || (v & 15) - WF_SYM_GLOBAL_DATA > 3) continue; const uint64_t b = E->binds[D[t]]; const bool same = ((b ^ v) & 0xffffffefull) == 0; lv_same += same; lv_diff += !same; if (!same && lv_diff < 6) fprintf(stderr, "ident %u: recorded %lx, engine %lx\n", D[t], v, b); }
}
static uint64_t lv_vk[256][3], lv_cast[3];
static void lv_types(uint32_t n) // what the recording lacks of the types in parentheses: a build has them from the declarations' pass
{
    static uint32_t st[MAXN]; uint32_t d = 0; static uint32_t op[MAXN + PAD];
    for (uint32_t i = 0; i < n; i += 1) { if (K[i] == 16) st[d++ & (MAXN - 1)] = i; if (K[i] == 17 && d != 0) op[i] = st[--d]; else op[i] = ~0u; }
    for (uint32_t i = 0; i < n; i += 1)
    {
        if (K[i] != 17 || op[i] == ~0u) continue;
        const uint32_t o = op[i], t = o + 1; if (!(ty_of_kind[K[t]] || TD[t] || K[t] == 58)) continue;
        WfType ty; uint32_t cp = t; E->failed = false;
        if (wf_parse_type_name_cold(E, cp, n, wf_walk_type(), &ty) != i + 1 || E->failed) { E->failed = false; lv_cast[2] += 1; continue; }
        lv_cast[D[i] == ty.word] += 1; if (D[i] != ty.word && lv_cast[0] < 4) fprintf(stderr, "ident cast at %u: recorded %x, engine %x\n", i, D[i], ty.word);
        D[i] = ty.word;
    }
    for (uint32_t i = 1; i < nval; i += 1) { lv_vk[K[vtok[i]]][val[i] == 0 ? 0 : 1] += 1; }
}
static uint64_t rv[MAXN + PAD], lv_odd[256]; // the recorded value of each token
AI uint64_t lv_mark(uint32_t lo, uint32_t t) { return (uint64_t)t << 32 | (uint64_t)(BUSTER_WF_TY_FLOAT | 3) << 8 | lo; }
static void lv_values(uint32_t n) // what the names pass says of values that aren't any yet
{
    memcpy(rv, out, 8 * (n + 1)); E->mop_count = 0;
    for (uint32_t i = 1; i < nval; i += 1)
    {
        const uint32_t t = vtok[i], k = K[t]; if (val[i] != 0) continue;
        if (k == WF_TOK_FLOAT) val[i] = lv_mark(0x30, t);
        else if (k == WF_TOK_INT64) { val[i] = wf_leaf_slow(E, t, WF_REG_R8); if (E->mop_count != 0) val[i] = lv_mark(LV_LEAF, t); E->mop_count = 0; }
        else if (k == 17 || k == WF_TOK_KW_SIZEOF) val[i] = lv_mark(LV_CONST, t);
        else if (k > 100) val[i] = lv_mark(LV_LEAF, t);
        else if (k == WF_TOK_IDENT && E->binds[D[t]] != 0) val[i] = E->binds[D[t]];
        else { lv_odd[k] += 1; if (k == 1 && lv_odd[1] < 8) fprintf(stderr, "ident without a value: %u %u [%u:%u] %u %u %u\n", K[t - 2], K[t - 1], k, D[t], K[t + 1], K[t + 2], K[t + 3]); }
    }
}
// Names of a stretch of tokens stand in the table as they do where today's function reads them, and go again.
static uint32_t nb_id[4096], nnb; static uint64_t nb_old[4096];
static void lv_bind(uint32_t a, uint32_t z)
{
    nnb = 0;
    for (uint32_t w = a; w < z; w += 64)
        for (uint64_t m = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(K + w), _mm512_set1_epi8(1)) & _bzhi_u64(~0ull, z - w < 64 ? z - w : 64); m != 0; m &= m - 1)
        {
            const uint32_t i = w + (uint32_t)_tzcnt_u64(m);
            if ((rv[i] & 0x80) != 0 && (E->binds[D[i]] & 15) != WF_SYM_TYPEDEF && nnb < 4096) { nb_id[nnb] = D[i]; nb_old[nnb++] = E->binds[D[i]]; E->binds[D[i]] = rv[i]; }
        }
}
static void lv_unbind(void) { while (nnb != 0) { nnb -= 1; E->binds[nb_id[nnb]] = nb_old[nnb]; } }
static uint16_t iat[MAXN + PAD]; static WfInitItem items[MAXN + PAD]; static uint32_t nitem; static uint64_t lv_cnt[8]; static int32_t lzero[MAXN / 2 + PAD][2]; static uint16_t lzi[MAXN + PAD];
static __attribute__((noinline)) void lv_lists(uint32_t n)
{
    nitem = 0;
    for (uint32_t i = 0; i < nlst; i += 1)
    {
        const uint32_t o = lsto[i], e = lste[i]; uint32_t ty = 0, p = o; int32_t at = 0; lzi[o] = (uint16_t)i; lzero[i][0] = lzero[i][1] = 0;
        if (K[o - 1] == 17)
        {
            ty = D[o - 1]; const uint32_t size = wf_type_byte_size(E, ty); E->fn_next_slot = (E->fn_next_slot - 15) & ~15; at = wf_frame_sub(E, (size + 15) & ~15u);
            const uint64_t v = wf_val_pack(WF_REG_RBP, BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_STACK, ty, at); lzero[i][0] = at; lzero[i][1] = (int32_t)((size + 15) & ~15u);
            uint32_t lo = 1, hi = nval; while (lo < hi) { const uint32_t m = (lo + hi) / 2; if (vtok[m] < o - 1) lo = m + 1; else hi = m; } // the value that stands at the `)`
            if (lo < nval && vtok[lo] == o - 1) val[lo] = v; else lv_cnt[0] += 1;
        }
        else
        {
            uint32_t j = o - 2; while (K[j] == 21) { uint32_t d = 1; while (d != 0) { j -= 1; d += K[j] == 21; d -= K[j] == 20; } j -= 1; }
            const uint64_t v = K[j] == 1 ? rv[j] : 0; if (v == 0) lv_cnt[1] += 1;
            if ((v & (BUSTER_WF_VAL_STACK | BUSTER_WF_VAL_LVAL)) == (BUSTER_WF_VAL_STACK | BUSTER_WF_VAL_LVAL)) { ty = wf_val_type(v); at = wf_val_disp(v); }
        }
        memset(iat + o, 0, 2 * (e - o + 2));
        if (ty == 0) { lv_cnt[2] += 1; continue; }
        lv_cnt[3] += 1;
        lv_bind(o, e); // an element's type decides whether it stands for a whole member
        WfInitWalk w = wf_init_begin_cold(E, WF_INIT_AUTO, at, ty); uint32_t guard = 0; const uint32_t it0 = nitem;
        while (guard++ < 4096 && wf_init_next(E, &w, &p, e, e, &items[nitem + 1]))
        {
            WfInitItem* const it = &items[++nitem]; uint32_t end = it->e;
            if (it->kind == WF_INIT_VALUE) { if (end == 0) end = wf_init_value_end(E->tile, it->s, e, it->whole); p = wf_init_behind_value(E, it->s, end, e, it->whole); }
            else if (it->kind == WF_INIT_BYTES) end = it->s + 1;
            if (end <= e) iat[end] = (uint16_t)nitem;
            if (end < e && K[end] == 23 && K[end + 1] == 19) iat[end + 1] = (uint16_t)nitem; // a comma behind the last element
            if (nitem > MAXN - 2) break;
        }
        wf_init_end(E, &w); lv_unbind(); if (E->failed) { E->failed = false; lv_cnt[7] += 1; }
    }
}
static __attribute__((noinline)) void lv_before(uint32_t n) // constants and lists, before the first round
{
    for (uint32_t j = 0; j < nconst; j += 1)
    {
        const uint32_t i = constl[j], t = vtok[i]; uint32_t size;
        if (K[t] == 17) size = wf_type_byte_size_fast(E, D[t]);
        else if (K[t + 2] == 1 && K[t + 3] == 17 && (E->binds[D[t + 2]] & 15) == 0 && rv[t + 2] == 0) { size = 8; lv_cnt[6] += 1; } // a type that only the function has: the engine is behind it
        else { uint32_t z = t + 1; while (GETB(dropb, z)) z += 1; lv_bind(t + 1, z); uint32_t nx; size = wf_eval_sizeof_size_cold(E, t + 1, z, false, &nx); lv_unbind(); E->mop_count = 0; if (E->failed) { E->failed = false; lv_cnt[6] += 1; } }
        val[i] = wf_val_pack(0, BUSTER_WF_VAL_IMM, wf_ty_scalar(3, true), (int32_t)size);
    }
    if (nlst != 0) lv_lists(n);
}
static void lv_chunk(uint8_t* k, uint32_t* d, uint8_t* pd, uint32_t n) // once a chunk
{
    n_tok = n; LT = *E->tile; LT.kind = k; LT.data = d; static uint8_t pde[MAXN + 2 * PAD]; for (uint32_t i = 0; i < n + 64; i += 1) pde[i] = pd[i]; LT.paren_depth = pde; // the compiler gives a `(` the depth of its `)`
    LT.count = n;
    E->tile = &LT; E->tok_kind = k; E->tok_data = d; E->expr_end = n; E->mop_count = 0; E->fn_next_slot = -0x30000000; E->expr_stk_top = 0; E->expr_cast_top = 0; E->dead = false;
    memset(E->expr_vstk, 0, 16 * sizeof E->expr_vstk[0]); wf_const_val_clear(E); nside = 0; nmarked = 0;
}
// What today's function has put out goes to the handle's rows.
AI void lv_put(uint32_t row, uint32_t two)
{
    const uint32_t k = E->mop_count; E->mop_count = 0;
    if (k <= 4u + 4u * two)
    {
        _mm256_storeu_si256((__m256i*)rows[row], _mm256_maskz_loadu_epi64((__mmask8)_bzhi_u32(15, k), E->mops));
        if (two) _mm256_storeu_si256((__m256i*)rows[row + 1], _mm256_maskz_loadu_epi64((__mmask8)_bzhi_u32(15, k < 4 ? 0 : k - 4), E->mops + 4));
    }
    else
    {
        memcpy(side + nside, E->mops, 8ull * k);
        _mm256_storeu_si256((__m256i*)rows[row], _mm256_setr_epi64x((long long)(LV_MARK | (uint64_t)k << 8 | (uint64_t)nside << 32), 0, 0, 0));
        if (two) _mm256_storeu_si256((__m256i*)rows[row + 1], _mm256_setzero_si256());
        nside += k; nmarked += 1;
    }
}
AI uint64_t lv_flags(uint64_t v, uint32_t cc, uint32_t rt) { if (cc == 0 || (rt & 0x40) == 0) return v; E->mop_count -= 1; return 0x260 | (uint64_t)cc << 32; } // a comparison's result that a condition takes stays in the flags
static __attribute__((noinline)) bool lv_index(uint64_t b, uint64_t x, uint8_t sreg, uint64_t* out_)
{
    if ((wf_val_type(b) & BUSTER_WF_TY_PTR_MASK) == 0) { const uint64_t t = b; b = x; x = t; }
    const uint32_t bty = wf_val_type(b); uint32_t ity = wf_val_type(x);
    const bool ptr = (bty & BUSTER_WF_TY_PTR_MASK) != 0 && !wf_ty_is_ptr_wide(bty) && ((bty & BUSTER_WF_TY_VOID) == 0 || wf_ty_arr_id(bty) != 0) && !wf_ty_is_void_pointer(bty);
    const uint32_t stride = ptr ? wf_type_pointee_size(E, bty) : 0;
    if (stride == 0) return false;
    const uint32_t ety = wf_ty_deref_ext(E, bty); uint8_t br = wf_val_reg(b); const uint32_t base_op = ((bty & BUSTER_WF_TY_ARRAY) != 0 ? WF_MOP_LEA_DISP : WF_MOP_LOAD_DISP) | (3u << 6);
    if (wf_val_is_imm(x))
    {
        uint64_t disp = wf_imm_to_u64(x, ity) * stride; uint32_t fl = BUSTER_WF_VAL_LVAL;
        if ((b & BUSTER_WF_VAL_LVAL) != 0)
        {
            if ((bty & BUSTER_WF_TY_ARRAY) != 0) { fl |= wf_val_is_stack(b) ? BUSTER_WF_VAL_STACK : 0; disp += (uint64_t)(int64_t)wf_val_disp(b); }
            else { wf_em_d(E, WF_MOP_LOAD_DISP | (3u << 6), sreg, br, wf_val_disp(b)); br = sreg; }
        }
        if (!wf_disp_fits32(disp) || !wf_disp_fits32(disp + stride)) { wf_emit_wide_addr_cold(E, sreg, br, disp); br = sreg; fl = BUSTER_WF_VAL_LVAL; disp = 0; }
        *out_ = wf_val_pack(br, fl, ety, (int32_t)disp); return true;
    }
    wf_load_widen_warm(E, x, WF_REG_R11, true);
    if ((b & BUSTER_WF_VAL_LVAL) != 0) { wf_em_d(E, base_op, sreg, br, wf_val_disp(b)); br = sreg; }
    if (stride - 1 < 8 && (stride & (stride - 1)) == 0) wf_em_raw(E, WF_MOP_LEA_SIB | (uint32_t)__builtin_ctz(stride) << 6 | (uint32_t)sreg << 8 | (uint32_t)br << 12 | (uint32_t)WF_REG_R11 << 16, 0);
    else wf_postfix_stride_add_cold(E, sreg, br, stride);
    *out_ = wf_val_pack(sreg, BUSTER_WF_VAL_LVAL, ety, 0); return true;
}
static __attribute__((noinline)) void lv_cond(uint64_t v) // jumps to its label if V is false
{
    const uint32_t ty = wf_val_type(v);
    if ((ty & BUSTER_WF_TY_PTR_MASK) != 0 || (ty & (BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_I128 | BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_VOID)) == 0)
    {
        if (wf_val_is_imm(v)) return; // the body's pass leaves the jump or the body out
        uint8_t reg = WF_REG_RAX; if ((v & BUSTER_WF_VAL_LVAL) == 0) reg = wf_val_reg(v); else wf_emit_load_warm(E, v, WF_REG_RAX);
        const uint32_t sz = wf_ty_size_log2(ty);
        wf_em_rr(E, WF_MOP_TEST_RR | (sz < 2 ? 2 : sz) << 6, reg, reg);
        wf_emit_mop_fast(E, wf_mop_pack(WF_MOP_JCC_REL32, 2u, 0u, 0u, WF_CC_E, BUSTER_WF_MOP_FLAG_BRANCH, LV_OWN));
    }
    else (void)wf_emit_cond_slow_cold(E, v, LV_OWN);
}
static __attribute__((noinline)) void lv_return(uint64_t v, uint32_t fty)
{
    const uint32_t rty = wf_val_type(v);
    E->fn_ret_type = fty;
    const uint32_t fbad = (fty & BUSTER_WF_TY_PTR_MASK) == 0 && ((fty & (BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PUNSIGNED)) != 0 || (fty & (BUSTER_WF_TY_I128 | BUSTER_WF_TY_BITFIELD)) == BUSTER_WF_TY_I128);
    const uint32_t rbad = (rty & BUSTER_WF_TY_PTR_MASK) == 0 && ((rty & (BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PUNSIGNED | BUSTER_WF_TY_VOID)) != 0 || (rty & (BUSTER_WF_TY_I128 | BUSTER_WF_TY_BITFIELD)) == BUSTER_WF_TY_I128);
    if (fbad != 0 || rbad != 0) wf_emit_return_special_cold(E, v, fty);
    else
    {
        if (((uint32_t)v & 63) != WF_REG_RAX) wf_emit_load_warm(E, v, WF_REG_RAX);
        if (wf_ty_size_log2(fty) != wf_ty_size_log2(rty) || wf_ty_size_log2(fty) < 2) wf_emit_return_convert_cold(E, fty, rty);
    }
}
static __attribute__((noinline)) void lv_arg(uint64_t v, uint32_t how)
{
    static const uint8_t ar[8] = { WF_REG_RDI, WF_REG_RSI, WF_REG_RDX, WF_REG_RCX, WF_REG_R8, WF_REG_R9, WF_REG_RAX, WF_REG_RAX };
    const uint8_t reg = ar[how & 7]; const uint32_t ty = wf_val_type(v);
    if ((how & 8) != 0 && (ty & ~7u) == 0 && (ty & 3) != 3) wf_load_widen_warm(E, v, reg, true);
    else wf_emit_load_warm(E, v, reg);
    if ((how & 16) != 0) wf_em_d(E, WF_MOP_STORE_DISP | (3u << 6), reg, WF_REG_RBP, LV_OWN);
}
#include "leave_call.h"
// A value that waits in a register while the right side calls: it is saved before the call's arguments and comes back behind its result.
static struct { uint16_t o, f; uint8_t reg; } waitl[MAXN]; static uint32_t nwait; static uint64_t lv_saved;
static uint16_t callr[MAXN / 64 + 8]; static uint16_t pick[MAXN + 64];
AI uint32_t lv_pick(const uint16_t* restrict bits, uint32_t n) // the numbers of the lanes whose bit is set
{
    uint32_t c = 0; __m256i ix = _mm256_setr_epi16(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    for (uint32_t w = 0; w < (n + 15) >> 4; w += 1) { _mm256_storeu_si256((__m256i*)(pick + c), _mm256_maskz_compress_epi16(bits[w], ix)); c += (uint32_t)_mm_popcnt_u32(bits[w]); ix = _mm256_add_epi16(ix, _mm256_set1_epi16(16)); }
    return c;
}
static void lv_ranks(uint32_t n) { uint32_t c = 0; for (uint32_t w = 0; w <= n >> 6; w += 1) { callr[w] = (uint16_t)c; c += (uint32_t)_mm_popcnt_u64(callb[w]); } }
AI uint32_t lv_rank(uint32_t t) { return callr[t >> 6] + (uint32_t)_mm_popcnt_u64(_bzhi_u64(callb[t >> 6], t & 63)); }
static __attribute__((noinline)) void lv_waits(uint32_t g, const Rec* restrict rec, uint32_t n)
{
    const uint32_t c = lv_pick(regl, n);
    for (uint32_t j = 0; j < c; j += 1) { const uint32_t i = pick[j], o = rec[i].O, f = rec[i].F; waitl[nwait].o = (uint16_t)o; waitl[nwait].f = (uint16_t)f; waitl[nwait].reg = regw[i] & 15; nwait += lv_rank(f) != lv_rank(o); }
}
static void lv_append(uint32_t row, const uint64_t* m, uint32_t k) // more micro-ops behind a row's
{
    const uint64_t a = rows[row][0]; uint32_t have = 0;
    if ((a & 0xff) == LV_MARK) { have = (uint32_t)(a >> 8) & 0xffffff; memcpy(E->mops, side + (a >> 32), 8ull * have); } else for (uint32_t z = 0; z < 4; z += 1) if (rows[row][z] != 0) E->mops[have++] = rows[row][z];
    memcpy(E->mops + have, m, 8ull * k); E->mop_count = have + k; lv_put(row, 0);
}
static uint16_t livem[MAXN + PAD];
static __attribute__((noinline)) void lv_live(void)
{
    uint32_t done = 0; static uint16_t cl[MAXN], callrow[MAXN + PAD]; { const Rec* c = KREC(G_CALL); for (uint32_t i = 0; i < kev[rounds_n - 1][G_CALL]; i += 1) callrow[c[i].O] = c[i].row; }
    for (uint32_t i = 0; i < nwait; i += 1)
        for (uint32_t t = waitl[i].o + 1u; t < waitl[i].f; t += 1)
        {
            if (!GETB(callb, t)) continue;
            if (livem[t] == 0) cl[done++] = (uint16_t)t; livem[t] |= (uint16_t)(1u << waitl[i].reg);
            const uint32_t d = PD[t]; do t += 1; while (!(K[t] == 17 && PD[t] == d - 1)); // its arguments' calls have nothing to save
        }
    for (uint32_t i = 0; i < done; i += 1)
    {
        const uint32_t t = cl[i], mask = livem[t]; uint64_t m[32]; livem[t] = 0; lv_saved += 1;
        E->mop_count = 0; wf_call_save_regs_cold(E, mask); uint32_t k = E->mop_count; memcpy(m, E->mops, 8 * k); lv_append(S0[t + 1] & 0xfff, m, k);
        E->mop_count = 0; wf_call_restore_regs_cold(E, mask); k = E->mop_count; memcpy(m, E->mops, 8 * k); lv_append(callrow[t], m, k);
    }
    nwait = 0;
}
static struct { uint32_t g; Rec q; uint64_t l, x; } lv_last;
static void lv_crash(int s) { char b[1200]; int k = snprintf(b, sizeof b, "signal %d in kind %u class %u: L %lx (token %u) X %lx (token %u) O %u row %u RW %x RT %x engine: %s; tokens:", s, lv_last.g, lv_last.q.R, lv_last.l, vtok[lv_last.q.L], lv_last.x, vtok[lv_last.q.X], lv_last.q.O, lv_last.q.row, lv_last.q.RW, lv_last.q.RT, E->fail_reason ? E->fail_reason : ""); for (int i = -12; i < 12; i += 1) k += snprintf(b + k, sizeof b - k, i == 0 ? " [%u:%u:%u]" : " %u:%u:%u", K[lv_last.q.O + i], D[lv_last.q.O + i], PD[lv_last.q.O + i]); k += snprintf(b + k, sizeof b - k, " initial L %lx X %lx; round of calls", lv_first[lv_last.q.L], lv_first[lv_last.q.X]); b[k++] = '\n'; (void)!write(2, b, k); _exit(3); }
#define LVDBG if (lv_debug) { lv_last.g = g; lv_last.q = q; lv_last.l = l; lv_last.x = x; }
// What has no kernel: ?:, and the elements of lists.
static uint64_t tsv[MAXN + PAD];
static __attribute__((noinline)) void lv_other(const Rec* restrict rec, uint32_t n)
{
    for (uint32_t i = 0; i < n; i += 1)
    {
        const Rec q = rec[i]; const uint8_t c = (uint8_t)q.R, rt = (uint8_t)q.RT & 15, rw = (uint8_t)q.RW & 15; const uint32_t g = G_OTHER; const uint64_t l = val[q.L], x = val[q.X];
        if (c == C_XTRA) // another operator writes its row, unless it is a list's: the object is cleared before its elements
        {
            const uint32_t z = lzi[q.O]; if (K[q.O] == 18 && lzero[z][1] != 0) { lv_n[g] += 1; wf_emit_zero_slot_cold(E, lzero[z][0], (uint32_t)lzero[z][1], 0); lv_put(q.row, 0); }
            continue;
        }
        LVDBG lv_n[g] += c != C_OPENI;
        if (c == C_INITC || c == C_OPENI)
        {
            const uint32_t k = iat[q.F]; const WfInitItem* const it = &items[k]; 
            if (k == 0) { lv_cnt[4] += 1; }
            else if (it->kind == WF_INIT_VALUE) { if (x == 0) lv_open[g] += 1; else wf_init_store_local(E, it, it->off, ISSTR(x) ? lv_value(&(Arg){ .v = x, .k = K[vtok[q.X]], .tok = vtok[q.X] }, WF_REG_RAX) : x); }
            else if (it->kind == WF_INIT_TEXT) { const uint32_t size = wf_type_byte_size(E, it->ty); uint32_t s = it->s; E->mop_count = 0; wf_emit_local_str_init_cold(E, &s, it->e, it->off, size, it->whole); }
            else { const uint32_t size = wf_type_byte_size(E, it->ty); for (uint32_t z = 0; z < it->count; z += 1) wf_init_store_local(E, it, it->off + (int32_t)(z * size), wf_val_pack(0, BUSTER_WF_VAL_IMM, wf_ty_scalar(2, false), (int32_t)it->bytes[z])); }
            lv_put(q.row, 0);
        }
        else if (c == C_QUES)
        {
            const uint8_t treg = ternrt[q.O] & 15;
            if (l == 0 || x == 0) lv_open[g] += 1;
            if ((l & 0x70) == 0x60) wf_emit_mop_fast(E, wf_mop_pack(WF_MOP_JCC_REL32, 2u, 0u, 0u, (uint32_t)(l >> 32) ^ 1u, BUSTER_WF_MOP_FLAG_BRANCH, LV_OWN)); else if (l != 0 && !wf_val_is_imm(l)) wf_emit_sc_branch_warm(E, l, 0, rw, false, LV_OWN);
            lv_put(rowi[xh[q.O]], 0);
            const uint32_t ty = wf_val_type(x);
            if (wf_ty_tern_in_memory(ty)) wf_emit_tern_addr(E, x, treg); else if (x != 0) wf_emit_load_warm(E, x, treg);
            wf_em_raw(E, WF_MOP_JMP_REL32 | (2u << 6) | (BUSTER_WF_MOP_FLAG_BRANCH << 20), LV_OWN); wf_em_raw(E, WF_MOP_LABEL | (BUSTER_WF_MOP_FLAG_LABEL << 20), LV_OWN);
            tsv[q.O] = ((uint64_t)LV_OWN << 32) | ((uint64_t)(ty & BUSTER_WF_TY_MASK) << 8) | ((wf_val_is_imm(x) && wf_val_disp(x) >= 0) ? 0x10u : 0u) | (wf_val_is_null_constant(x) ? BUSTER_WF_COND_NULL : 0u) | treg;
            lv_put(q.row, 0);
        }
        else if (c == C_LANDV || c == C_LORV)
        {
            const uint32_t sc = c == C_LANDV ? 1 : 2; if (l == 0 || x == 0 || wf_val_is_imm(l)) lv_open[g] += 1; 
            if ((l & 0x70) == 0x60) wf_emit_mop_fast(E, wf_mop_pack(WF_MOP_JCC_REL32, 2u, 0u, 0u, (uint32_t)(l >> 32) ^ (sc == 1), BUSTER_WF_MOP_FLAG_BRANCH, LV_OWN)); else if (l != 0 && !wf_val_is_imm(l)) wf_emit_sc_branch_warm(E, l, 0, rw, sc == 2, LV_OWN);
            lv_put(rowi[xh[q.O]], 0);
            const uint8_t right = wf_sreg[(slot_of[rw] + 1) & 7]; uint64_t r = x;
            if ((x & 0x70) == 0x60) { wf_em_raw(E, WF_MOP_SETCC | (2u << 6) | (uint32_t)right << 8 | (uint32_t)(x >> 32) << 16, 0); r = wf_val_pack(right, 0, wf_ty_scalar(2, false), 0); }
            if (x != 0) val[q.L] = wf_expr_sc_val_reduce_cold(E, r, rt, LV_OWN, sc);
            lv_put(q.row, 0);
        }
        else if (c == C_TERN) { uint64_t v = l; if (x == 0) lv_open[g] += 1; else v = wf_expr_tern_reduce_cold(E, tsv[q.O], x); val[q.L] = v; lv_put(q.row, 0); }
        else { lv_open[g] += 1; lv_cnt[5] += 1; _mm256_storeu_si256((__m256i*)rows[q.row], _mm256_setzero_si256()); }
    }
    val[0] = 0;
}
// One kernel's operators that left: G their kind, REC the kernel's records, ESC how many left (their numbers are in PICK).
static __attribute__((noinline)) void lv_kernel(uint32_t g, const Rec* restrict rec, uint32_t n, uint32_t esc, uint64_t* restrict val)
{
    (void)n; for (uint32_t j = 0; j < esc; j += 1)
        {
            const Rec q = rec[pick[j]]; const uint8_t c = (uint8_t)q.R, rt = (uint8_t)q.RT & 15, rw = (uint8_t)q.RW & 15;
            const uint64_t l = val[q.L], x = val[q.X]; uint64_t v = 0; uint32_t two = 0, to = q.L;
            lv_n[g] += 1; LVDBG
            switch (g)
            {
            case G_CAS: two = 1; // as the others
            case G_BIN:
            case G_ASG:
                if (l == 0 || x == 0) { lv_open[g] += 1; v = l | x; break; }
                { const WfApplied r = wf_apply_binary_warm(E, l, x, (c + 16u) << 9, rt, slot_of[rw]); v = lv_flags(r.v, r.cc, q.RT); } break;
            case G_MEM:
                if (l == 0) { lv_open[g] += 1; break; }
                { uint64_t b = l; if (c == C_ARROW && wf_val_is_lval(l) && (wf_val_type(l) & BUSTER_WF_TY_ARRAY) == 0) { wf_em_d(E, WF_MOP_LOAD_DISP | (3u << 6), rw, wf_val_reg(l), wf_val_disp(l)); b = wf_val_pack(rw, 0, wf_val_type(l), 0); } E->expr_io[0] = b; } E->expr_io[1] = q.O; E->expr_io[2] = 0; E->expr_io[3] = slot_of[rw]; v = wf_expr_postfix_slow_io_cold(E); break;
            case G_PRE:
                to = q.X; if (x == 0) { lv_open[g] += 1; break; }
                if (c == C_SIZEOF && K[vtok[q.X]] == 17 && wf_val_is_imm(x)) v = x; // of a type: its size already
                else if (c == C_SIZEOF) { lv_sizeof(&q); v = wf_val_pack(0, BUSTER_WF_VAL_IMM, wf_ty_scalar(3, true), (int32_t)wf_type_byte_size(E, wf_val_type(x))); }
                else { E->expr_io[0] = x; E->expr_io[1] = c == C_CAST ? 0xfeu | (uint64_t)rt << 8 | (uint64_t)D[q.O] << 16 : K[q.O] | (uint64_t)rt << 8; v = wf_expr_unary_io_cold(E); v = lv_flags(v, (uint32_t)E->expr_io[3], q.RT); } break;
            case G_IDX: if (l == 0 || x == 0 || !lv_index(l, x, rw, &v)) lv_open[g] += 1; two = 1; break;
            case G_LEAF:
                if (K[q.O] <= 100) v = (l & 0xf0) == 0 ? wf_leaf_warm(E, q.O, rw, 0) : wf_leaf_slow(E, q.O, rw);
                else { uint32_t z = q.O + 1; if (K[z] == 16) { while (!(K[z] == 17 && PD[z] == PD[q.O])) z += 1; z += 1; } while (GETB(dropb, z)) z += 1; lv_bind(q.O + 1, z); E->expr_end = z; const uint8_t kz = K[z]; K[z] = WF_TOK_SEMI; v = wf_eval_value(E, q.O, (uint32_t)rw << 8).v; K[z] = kz; E->expr_end = n_tok; lv_unbind(); if (E->failed) { E->failed = false; lv_open[g] += 1; } } break;
            case G_STEP:
            {
                const uint32_t f = kt_step[c]; const bool post = (f & 2) != 0; const uint8_t dst = post ? rw : rt; const uint64_t o = post ? l : x; to = post ? q.L : q.X; two = 1;
                if (o == 0) { lv_open[g] += 1; break; }
                v = wf_emit_incdec_warm(E, o, f, dst);
                if (v == UINT64_MAX) { if (post) v = wf_emit_post_incdec_cold(E, o, (f & 1) != 0, dst); else { E->expr_io[0] = o; E->expr_io[1] = K[q.O] | (uint64_t)dst << 8; v = wf_expr_unary_io_cold(E); } } break;
            }
            case G_COND:
                if (c == C_LAND || c == C_LOR) { if (l == 0) { lv_open[g] += 1; v = x; break; } if (wf_val_is_imm(l)) lv_open[g] += 1; wf_emit_sc_branch_warm(E, l, 0, rw, c == C_LOR, LV_OWN); v = x; }
                else { to = 0; if (x == 0) { lv_open[g] += 1; break; } if (c == C_RET) lv_return(x, retty[vtok[q.X]]); else lv_cond(x); } break;
            case G_ARG: to = 0; if (q.row == 0) { lv_n[g] -= 1; continue; } { const uint64_t a = val[q.O]; if (a == 0) { lv_open[g] += 1; break; } lv_arg(a, q.L); } break;
            case G_CALL: v = lv_call(&q); two = 2; break;
            }
            if (two != 2) lv_put(q.row, two);
            val[to] = v;
        }
    val[0] = 0;
}
