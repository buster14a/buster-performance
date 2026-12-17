// Disposable measurement-only census & timing instrumentation for buster#5227 / buster#5261.
// Never merged into buster14a/buster; compiled only into temporary probes under ~/buster-fast-bench/census-5227-5261/.

#if defined(BUSTER_WF_MERKLE_TIME) || defined(BUSTER_WF_MERKLE_CENSUS)

#ifndef WF_MC_IMPL

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MC_TAINT_LINE         = 1u << 0,
    MC_TAINT_FILE         = 1u << 1,
    MC_TAINT_COUNTER      = 1u << 2,
    MC_TAINT_DATE_TIME    = 1u << 3,
    MC_TAINT_LOCAL_STATIC = 1u << 4,
    MC_TAINT_RODATA       = 1u << 5,
    MC_TAINT_INLINE_ASM   = 1u << 6,
    MC_TAINT_LABEL_DATA   = 1u << 7,
    MC_TAINT_DEFERRED_REF = 1u << 8,
};

#ifdef BUSTER_WF_MERKLE_TIME
static inline uint64_t wf_mt_rdtscp(void)
{
    unsigned int aux = 0u;
    return __builtin_ia32_rdtscp(&aux);
}
static void wf_mt_fn_enter(WfEngine* eng, uint32_t fn_id, uint32_t body_len);
static void wf_mt_fn_exit(WfEngine* eng, uint32_t fn_id);
static void wf_mt_enc_enter(WfEngine* eng);
static void wf_mt_enc_exit(WfEngine* eng);
#endif

#ifdef BUSTER_WF_MERKLE_CENSUS
extern uint8_t g_mc_dyn_hit_mask;
extern uint8_t g_mc_cur_def_taint;
extern bool g_mc_active;
extern bool g_mc_in_fn;

static inline uint8_t wf_mc_dyn_bit(uint8_t dyn_kind)
{
    uint8_t b = 0u;
    if (dyn_kind == 1u) { b = (uint8_t)MC_TAINT_LINE; }
    else if (dyn_kind == 2u || dyn_kind == 6u) { b = (uint8_t)MC_TAINT_FILE; }
    else if (dyn_kind == 3u) { b = (uint8_t)MC_TAINT_COUNTER; }
    else if (dyn_kind == 4u || dyn_kind == 5u) { b = (uint8_t)MC_TAINT_DATE_TIME; }
    return b;
}

static void wf_mc_fn_enter(WfEngine* eng, uint32_t fn_id, uint32_t ret_type,
                           uint32_t flags_nparams, uint32_t body_start, uint32_t body_end);
static void wf_mc_fn_after_pop(WfEngine* eng, uint32_t fn_id, uint32_t ret_type,
                               uint32_t flags_nparams, uint32_t body_start, uint32_t body_end,
                               uint32_t mops_delta);
static void wf_mc_fn_after_sym(WfEngine* eng, uint32_t fn_id);
static void wf_mc_on_local_static(void);
static void wf_mc_on_inline_asm(void);
static void wf_mc_on_layout_type(WfEngine* eng, uint32_t ty);
static void wf_mc_on_member_lookup(WfEngine* eng, uint32_t sid, uint32_t fid, WfVal mf);
static void wf_mc_tu_finish(WfEngine* eng, uint32_t tu_idx, const char* tu_path);
#endif

#else // WF_MC_IMPL

// ============================================================================
// PART 1: TIMING MODE (BUSTER_WF_MERKLE_TIME)
// ============================================================================
#ifdef BUSTER_WF_MERKLE_TIME

#define WF_MT_MAX_REPS 32u
#define WF_MT_WIN_CAP  8192u

typedef struct WfMtFnMeta
{
    uint32_t tu_idx;
    uint32_t body_toks;
    uint32_t mops;
    uint32_t is_deferred;
    char name[96];
} WfMtFnMeta;

typedef struct WfMtState
{
    bool active;
    bool in_fn;
    uint32_t cur_tu_idx;
    uint32_t rep;
    uint32_t reps_total;
    uint32_t fn_cursor;
    uint32_t fn_count;
    uint32_t fn_cap;
    uint32_t cur_fn;
    uint64_t cur_fn_t0;
    uint64_t cur_fn_mops_start;
    uint64_t cur_fn_win_mops_start;
    uint64_t cur_fn_enc_sub_before;
    uint64_t nested_enc_ticks;
    uint32_t enc_depth;
    uint64_t enc_t0;
    uint32_t win_cnt;
    uint32_t win_fn[WF_MT_WIN_CAP];
    uint64_t win_mops[WF_MT_WIN_CAP];
    double empty_rdtscp_ticks;
    WfMtFnMeta* meta;
    uint64_t* fb_ticks[WF_MT_MAX_REPS];
    double* enc_ticks[WF_MT_MAX_REPS];
} WfMtState;

static WfMtState g_mt;

static void wf_mt_ensure_cap(uint32_t idx)
{
    if (idx < g_mt.fn_cap) { return; }
    const uint32_t old_cap = g_mt.fn_cap;
    uint32_t new_cap = old_cap == 0u ? 4096u : old_cap * 2u;
    while (new_cap <= idx) { new_cap *= 2u; }
    g_mt.meta = (WfMtFnMeta*)realloc(g_mt.meta, (size_t)new_cap * sizeof(WfMtFnMeta));
    memset(g_mt.meta + old_cap, 0, (size_t)(new_cap - old_cap) * sizeof(WfMtFnMeta));
    for (uint32_t r = 0u; r < WF_MT_MAX_REPS; r += 1u)
    {
        g_mt.fb_ticks[r] = (uint64_t*)realloc(g_mt.fb_ticks[r], (size_t)new_cap * sizeof(uint64_t));
        memset(g_mt.fb_ticks[r] + old_cap, 0, (size_t)(new_cap - old_cap) * sizeof(uint64_t));
        g_mt.enc_ticks[r] = (double*)realloc(g_mt.enc_ticks[r], (size_t)new_cap * sizeof(double));
        memset(g_mt.enc_ticks[r] + old_cap, 0, (size_t)(new_cap - old_cap) * sizeof(double));
    }
    g_mt.fn_cap = new_cap;
}

static void wf_mt_reset_all(void)
{
    free(g_mt.meta);
    for (uint32_t r = 0u; r < WF_MT_MAX_REPS; r += 1u)
    {
        free(g_mt.fb_ticks[r]);
        free(g_mt.enc_ticks[r]);
    }
    memset(&g_mt, 0, sizeof(g_mt));
}

static void wf_mt_fn_enter(WfEngine* eng, uint32_t fn_id, uint32_t body_len)
{
    if (!g_mt.active || eng->pre_capturing) { return; }
    const uint32_t idx = g_mt.fn_cursor++;
    if (g_mt.rep == 0u)
    {
        wf_mt_ensure_cap(idx);
        WfMtFnMeta* const m = &g_mt.meta[idx];
        m->tu_idx = g_mt.cur_tu_idx;
        m->body_toks = body_len;
        m->is_deferred = eng->emitting_deferred ? 1u : 0u;
        const uint8_t* const sp = wf_ident_ptr(eng, fn_id);
        uint32_t sl = eng->ident_str_len[fn_id];
        if (sl >= sizeof(m->name)) { sl = (uint32_t)sizeof(m->name) - 1u; }
        memcpy(m->name, sp, sl);
        m->name[sl] = '\0';
        g_mt.fn_count = idx + 1u;
    }
    g_mt.cur_fn = idx;
    g_mt.cur_fn_mops_start = eng->stats.total_mops + (uint64_t)eng->mop_count;
    g_mt.cur_fn_win_mops_start = g_mt.cur_fn_mops_start;
    g_mt.cur_fn_enc_sub_before = g_mt.nested_enc_ticks;
    g_mt.in_fn = true;
    g_mt.cur_fn_t0 = wf_mt_rdtscp();
}

static void wf_mt_fn_exit(WfEngine* eng, uint32_t fn_id)
{
    (void)fn_id;
    if (!g_mt.active || eng->pre_capturing) { return; }
    const uint64_t t1 = wf_mt_rdtscp();
    const uint32_t idx = g_mt.cur_fn;
    const uint64_t enc_sub = g_mt.nested_enc_ticks - g_mt.cur_fn_enc_sub_before;
    const uint64_t total_dt = t1 >= g_mt.cur_fn_t0 ? (t1 - g_mt.cur_fn_t0) : 0u;
    const uint64_t fb_dt = total_dt >= enc_sub ? (total_dt - enc_sub) : 0u;
    const uint64_t mops_now = eng->stats.total_mops + (uint64_t)eng->mop_count;
    if (g_mt.rep == 0u)
    {
        g_mt.meta[idx].mops = (uint32_t)(mops_now - g_mt.cur_fn_mops_start);
    }
    g_mt.fb_ticks[g_mt.rep][idx] = fb_dt;
    const uint64_t rem_mops = mops_now >= g_mt.cur_fn_win_mops_start ? (mops_now - g_mt.cur_fn_win_mops_start) : 0u;
    if (g_mt.win_cnt < WF_MT_WIN_CAP)
    {
        g_mt.win_fn[g_mt.win_cnt] = idx;
        g_mt.win_mops[g_mt.win_cnt] = rem_mops > 0u ? rem_mops : 1u;
        g_mt.win_cnt += 1u;
    }
    g_mt.in_fn = false;
}

static void wf_mt_enc_enter(WfEngine* eng)
{
    (void)eng;
    if (!g_mt.active) { return; }
    if (g_mt.enc_depth == 0u)
    {
        g_mt.enc_t0 = wf_mt_rdtscp();
    }
    g_mt.enc_depth += 1u;
}

static void wf_mt_enc_exit(WfEngine* eng)
{
    if (!g_mt.active) { return; }
    if (g_mt.enc_depth == 0u) { return; }
    g_mt.enc_depth -= 1u;
    if (g_mt.enc_depth != 0u) { return; }
    const uint64_t t1 = wf_mt_rdtscp();
    const uint64_t dt = t1 >= g_mt.enc_t0 ? (t1 - g_mt.enc_t0) : 0u;
    const uint64_t mops_now = eng->stats.total_mops + (uint64_t)eng->mop_count;
    if (g_mt.in_fn)
    {
        g_mt.nested_enc_ticks += dt;
        const uint64_t cur_mops = mops_now >= g_mt.cur_fn_win_mops_start ? (mops_now - g_mt.cur_fn_win_mops_start) : 0u;
        if (cur_mops > 0u && g_mt.win_cnt < WF_MT_WIN_CAP)
        {
            g_mt.win_fn[g_mt.win_cnt] = g_mt.cur_fn;
            g_mt.win_mops[g_mt.win_cnt] = cur_mops;
            g_mt.win_cnt += 1u;
        }
        g_mt.cur_fn_win_mops_start = mops_now;
    }
    if (g_mt.win_cnt > 0u && dt > 0u)
    {
        uint64_t tot_m = 0u;
        for (uint32_t i = 0u; i < g_mt.win_cnt; i += 1u) { tot_m += g_mt.win_mops[i]; }
        if (tot_m > 0u)
        {
            const double inv = (double)dt / (double)tot_m;
            for (uint32_t i = 0u; i < g_mt.win_cnt; i += 1u)
            {
                g_mt.enc_ticks[g_mt.rep][g_mt.win_fn[i]] += (double)g_mt.win_mops[i] * inv;
            }
        }
    }
    g_mt.win_cnt = 0u;
}

static int wf_mt_cmp_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static int wf_mt_cmp_dbl(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

static void wf_mt_write_tsv(const char* tsv_path, const char* corpus_name,
                            double hw_fb_cyc, double hw_enc_cyc, double hw_total_cyc)
{
    const uint32_t n = g_mt.fn_count;
    const uint32_t reps = g_mt.reps_total;
    double* const fb_med = (double*)calloc(n ? n : 1u, sizeof(double));
    double* const fb_adj = (double*)calloc(n ? n : 1u, sizeof(double));
    double* const enc_med = (double*)calloc(n ? n : 1u, sizeof(double));
    double sum_fb_raw = 0.0;
    double sum_fb_adj = 0.0;
    double sum_enc = 0.0;
    uint64_t tmp_u[WF_MT_MAX_REPS];
    double tmp_d[WF_MT_MAX_REPS];

    for (uint32_t i = 0u; i < n; i += 1u)
    {
        for (uint32_t r = 0u; r < reps; r += 1u)
        {
            tmp_u[r] = g_mt.fb_ticks[r][i];
            tmp_d[r] = g_mt.enc_ticks[r][i];
        }
        qsort(tmp_u, reps, sizeof(uint64_t), wf_mt_cmp_u64);
        qsort(tmp_d, reps, sizeof(double), wf_mt_cmp_dbl);
        const double fm = (double)tmp_u[reps / 2u];
        const double fa = fm > g_mt.empty_rdtscp_ticks ? (fm - g_mt.empty_rdtscp_ticks) : 0.0;
        const double em = tmp_d[reps / 2u];
        fb_med[i] = fm;
        fb_adj[i] = fa;
        enc_med[i] = em;
        sum_fb_raw += fm;
        sum_fb_adj += fa;
        sum_enc += em;
    }

    const double fb_scale = sum_fb_adj > 0.0 ? (hw_fb_cyc / sum_fb_adj) : 1.0;
    const double enc_scale = sum_enc > 0.0 ? (hw_enc_cyc / sum_enc) : fb_scale;
    const double ovh_pct = sum_fb_raw > 0.0 ? (100.0 * (sum_fb_raw - sum_fb_adj) / sum_fb_raw) : 0.0;

    printf("=== TIMING SUMMARY (%s) ===\n", corpus_name);
    printf("funcs=%u reps=%u empty_rdtscp=%.2f ticks rdtscp_ovh=%.2f%% fb_scale=%.4f cyc/tick enc_scale=%.4f cyc/tick\n",
           n, reps, g_mt.empty_rdtscp_ticks, ovh_pct, fb_scale, enc_scale);
    printf("hw_total=%.3fM hw_fb=%.3fM hw_enc=%.3fM hw_fb_enc=%.3fM (%.2f%% of warm total)\n",
           hw_total_cyc / 1e6, hw_fb_cyc / 1e6, hw_enc_cyc / 1e6,
           (hw_fb_cyc + hw_enc_cyc) / 1e6,
           hw_total_cyc > 0.0 ? 100.0 * (hw_fb_cyc + hw_enc_cyc) / hw_total_cyc : 0.0);

    if (tsv_path != NULL && strcmp(tsv_path, "none") != 0)
    {
        FILE* const f = fopen(tsv_path, "w");
        if (f != NULL)
        {
            fprintf(f, "fn_idx\ttu_idx\tfn_name\tis_deferred\tbody_toks\tmops\tfb_ticks_raw\tfb_ticks_adj\tenc_ticks\tfb_cyc\tenc_cyc\ttotal_fb_enc_cyc\n");
            for (uint32_t i = 0u; i < n; i += 1u)
            {
                const double fc = fb_adj[i] * fb_scale;
                const double ec = enc_med[i] * enc_scale;
                fprintf(f, "%u\t%u\t%s\t%u\t%u\t%u\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\n",
                        i, g_mt.meta[i].tu_idx, g_mt.meta[i].name, g_mt.meta[i].is_deferred,
                        g_mt.meta[i].body_toks, g_mt.meta[i].mops,
                        fb_med[i], fb_adj[i], enc_med[i], fc, ec, fc + ec);
            }
            fclose(f);
        }
    }
    free(fb_med);
    free(fb_adj);
    free(enc_med);
}

#endif // BUSTER_WF_MERKLE_TIME

// ============================================================================
// PART 2: CENSUS + MERKLE HASH + PAYLOAD DUMP MODE (BUSTER_WF_MERKLE_CENSUS)
// ============================================================================
#ifdef BUSTER_WF_MERKLE_CENSUS

uint8_t g_mc_dyn_hit_mask = 0u;
uint8_t g_mc_cur_def_taint = 0u;
bool g_mc_active = false;
bool g_mc_in_fn = false;

// --- Clean self-contained SHA-256 (FIPS 180-4) ---
typedef struct WfMcSha256
{
    uint32_t state[8];
    uint64_t bitlen;
    uint8_t buf[64];
    uint32_t buflen;
} WfMcSha256;

static const uint32_t g_mc_sha_k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

static inline uint32_t wf_mc_rotr32(uint32_t x, uint32_t n) { return (x >> n) | (x << (32u - n)); }

static void wf_mc_sha_transform(WfMcSha256* ctx, const uint8_t block[64])
{
    uint32_t w[64];
    for (uint32_t i = 0u; i < 16u; i += 1u)
    {
        w[i] = ((uint32_t)block[i * 4u] << 24) | ((uint32_t)block[i * 4u + 1u] << 16) |
               ((uint32_t)block[i * 4u + 2u] << 8) | (uint32_t)block[i * 4u + 3u];
    }
    for (uint32_t i = 16u; i < 64u; i += 1u)
    {
        const uint32_t s0 = wf_mc_rotr32(w[i - 15u], 7u) ^ wf_mc_rotr32(w[i - 15u], 18u) ^ (w[i - 15u] >> 3);
        const uint32_t s1 = wf_mc_rotr32(w[i - 2u], 17u) ^ wf_mc_rotr32(w[i - 2u], 19u) ^ (w[i - 2u] >> 10);
        w[i] = w[i - 16u] + s0 + w[i - 7u] + s1;
    }
    uint32_t a = ctx->state[0], b = ctx->state[1], c = ctx->state[2], d = ctx->state[3];
    uint32_t e = ctx->state[4], f = ctx->state[5], g = ctx->state[6], h = ctx->state[7];
    for (uint32_t i = 0u; i < 64u; i += 1u)
    {
        const uint32_t S1 = wf_mc_rotr32(e, 6u) ^ wf_mc_rotr32(e, 11u) ^ wf_mc_rotr32(e, 25u);
        const uint32_t ch = (e & f) ^ ((~e) & g);
        const uint32_t t1 = h + S1 + ch + g_mc_sha_k[i] + w[i];
        const uint32_t S0 = wf_mc_rotr32(a, 2u) ^ wf_mc_rotr32(a, 13u) ^ wf_mc_rotr32(a, 22u);
        const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t t2 = S0 + maj;
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }
    ctx->state[0] += a; ctx->state[1] += b; ctx->state[2] += c; ctx->state[3] += d;
    ctx->state[4] += e; ctx->state[5] += f; ctx->state[6] += g; ctx->state[7] += h;
}

static void wf_mc_sha_init(WfMcSha256* ctx)
{
    ctx->state[0] = 0x6a09e667u; ctx->state[1] = 0xbb67ae85u; ctx->state[2] = 0x3c6ef372u; ctx->state[3] = 0xa54ff53au;
    ctx->state[4] = 0x510e527fu; ctx->state[5] = 0x9b05688cu; ctx->state[6] = 0x1f83d9abu; ctx->state[7] = 0x5be0cd19u;
    ctx->bitlen = 0u;
    ctx->buflen = 0u;
}

static void wf_mc_sha_update(WfMcSha256* ctx, const void* data, size_t len)
{
    const uint8_t* p = (const uint8_t*)data;
    ctx->bitlen += (uint64_t)len * 8u;
    if (ctx->buflen > 0u)
    {
        const size_t take = (64u - ctx->buflen < len) ? (64u - ctx->buflen) : len;
        memcpy(ctx->buf + ctx->buflen, p, take);
        ctx->buflen += (uint32_t)take;
        p += take;
        len -= take;
        if (ctx->buflen == 64u)
        {
            wf_mc_sha_transform(ctx, ctx->buf);
            ctx->buflen = 0u;
        }
    }
    while (len >= 64u)
    {
        wf_mc_sha_transform(ctx, p);
        p += 64u;
        len -= 64u;
    }
    if (len > 0u)
    {
        memcpy(ctx->buf, p, len);
        ctx->buflen = (uint32_t)len;
    }
}

static inline void wf_mc_sha_u8(WfMcSha256* ctx, uint8_t v) { wf_mc_sha_update(ctx, &v, 1u); }
static inline void wf_mc_sha_u32(WfMcSha256* ctx, uint32_t v) { wf_mc_sha_update(ctx, &v, 4u); }
static inline void wf_mc_sha_u64(WfMcSha256* ctx, uint64_t v) { wf_mc_sha_update(ctx, &v, 8u); }

static void wf_mc_sha_final128(WfMcSha256* ctx, uint64_t* out_lo, uint64_t* out_hi)
{
    uint32_t i = ctx->buflen;
    ctx->buf[i++] = 0x80u;
    if (i > 56u)
    {
        while (i < 64u) { ctx->buf[i++] = 0u; }
        wf_mc_sha_transform(ctx, ctx->buf);
        i = 0u;
    }
    while (i < 56u) { ctx->buf[i++] = 0u; }
    for (uint32_t b = 0u; b < 8u; b += 1u)
    {
        ctx->buf[56u + b] = (uint8_t)(ctx->bitlen >> (56u - b * 8u));
    }
    wf_mc_sha_transform(ctx, ctx->buf);
    *out_lo = ((uint64_t)ctx->state[0] << 32) | (uint64_t)ctx->state[1];
    *out_hi = ((uint64_t)ctx->state[2] << 32) | (uint64_t)ctx->state[3];
}

// --- Payload binary structs (WFMK v2, includes h_sig_lo/hi) ---
typedef struct WfMkFileHdr
{
    uint32_t magic;
    uint32_t version;
    uint32_t fn_count;
    uint32_t pad;
} WfMkFileHdr;

typedef struct WfMkFnHdr
{
    uint32_t fn_idx;
    uint32_t tu_idx;
    uint32_t body_toks;
    uint32_t norm_tok_bytes;
    uint32_t dep_cnt;
    uint32_t text_bytes;
    uint32_t rodata_bytes;
    uint32_t reloc_cnt;
    uint32_t taint_flags;
    uint32_t mops;
    uint64_t sig_lo;
    uint64_t sig_hi;
    uint64_t merkle_whole_lo;
    uint64_t merkle_whole_hi;
    uint64_t merkle_field_lo;
    uint64_t merkle_field_hi;
} WfMkFnHdr;

typedef struct WfMkDep
{
    uint64_t env_digest_lo;
    uint32_t sym_id_key;
    uint16_t dep_kind;
    uint16_t flags;
} WfMkDep;

typedef struct WfMkReloc
{
    uint32_t rel_off;
    uint32_t rtype;
    int32_t addend;
    uint32_t target_slot;
} WfMkReloc;

// --- Per-function census tracking (deferred to post-.o TU finish so lazy structs materialize deterministically!) ---
typedef struct WfMcRefId
{
    uint32_t id;
    WfBind snap_bind;
    uint32_t snap_tag_sid;
    uint8_t is_tag_ref;
    uint8_t is_enum_tag_ref;
    const char* sp;
    uint32_t slen;
} WfMcRefId;

typedef struct WfMcConsultedField
{
    uint32_t sid;
    uint32_t fid;
    uint32_t byte_off;
    uint32_t field_type;
    uint32_t bf_meta;
    const char* fname;
    uint32_t flen;
} WfMcConsultedField;

typedef struct WfMcFnRec
{
    uint32_t fn_idx;
    uint32_t tu_idx;
    uint32_t sym_idx;
    uint32_t fn_id;
    uint32_t ret_type;
    uint32_t flags_nparams;
    uint32_t body_toks;
    uint32_t mops;
    uint32_t is_static;
    uint32_t is_deferred;
    uint32_t is_variadic;
    uint32_t nparams;
    uint32_t pragma_pack;
    uint32_t text_off;
    uint32_t text_bytes;
    uint32_t reloc_cnt;
    uint32_t rodata_reloc_cnt;
    uint32_t sym_reloc_cnt;
    uint32_t tls_reloc_cnt;
    uint32_t rodata_start;
    uint32_t rodata_bytes;
    uint32_t local_static_bytes;
    uint32_t local_static_cnt;
    uint32_t data_reloc_delta;
    uint32_t label_data_delta;
    uint32_t taint_flags;
    uint32_t n_callees;
    uint32_t n_deferred_callees;
    uint32_t n_structs;
    uint32_t n_consulted_fields;
    uint32_t n_layout_structs;
    uint32_t n_typedefs;
    uint32_t n_globals;
    uint32_t n_enums;
    uint64_t h_body_lo, h_body_hi;
    uint64_t h_sig_lo, h_sig_hi;
    uint64_t h_whole_lo, h_whole_hi;
    uint64_t h_field_lo, h_field_hi;
    char tu_base[96];
    char fn_name[96];
    // Per-TU temporary snapshots (freed at end of wf_mc_tu_finish)
    uint32_t* snap_param_ids;
    uint32_t* snap_param_types;
    WfMcRefId* snap_refs;
    uint32_t snap_ref_cnt;
    WfMcConsultedField* snap_cfields;
    uint32_t snap_cfield_cnt;
    uint32_t* snap_layout_sids;
    uint32_t snap_layout_cnt;
    // Optional payload data (only populated when dump_payloads == true)
    uint8_t* norm_tok_buf;
    uint32_t norm_tok_len;
    WfMkDep* deps;
    uint32_t dep_cnt;
    uint8_t* text_buf;
    uint8_t* rodata_buf;
    WfMkReloc* relocs;
} WfMcFnRec;

typedef struct WfMcState
{
    uint32_t cur_tu_idx;
    uint32_t tu_fn_start;
    bool dump_payloads;
    FILE* dep_fp;
    // Per-function scratch
    uint32_t cur_fn_idx;
    uint32_t cur_rodata_before;
    uint32_t cur_data_before;
    uint32_t cur_bss_before;
    uint32_t cur_tdata_before;
    uint32_t cur_tbss_before;
    uint32_t cur_data_reloc_before;
    uint32_t cur_label_data_before;
    uint32_t cur_local_static_cnt;
    uint32_t cur_inline_asm_cnt;
    uint32_t cur_dyn_taint;
    uint32_t cur_param_n;
    uint32_t cur_param_ids[BUSTER_WF_MAX_PARAMS];
    uint32_t cur_param_types[BUSTER_WF_MAX_PARAMS];
    bool cur_is_variadic;
    uint8_t cur_pragma_pack;

    // Pre-body refs
    WfMcRefId* refs;
    uint32_t ref_cnt;
    uint32_t ref_cap;
    uint32_t* ref_seen_gen;
    uint32_t ref_gen;

    // Consulted fields & layout sids during current function
    WfMcConsultedField* cfields;
    uint32_t cfield_cnt;
    uint32_t cfield_cap;
    uint32_t* layout_sid_gen;
    uint32_t layout_gen;
    uint32_t layout_sids_list[4096];
    uint32_t layout_sid_cnt;

    // Deferred fn id set for current TU
    uint32_t* def_fn_gen;
    uint32_t def_tu_gen;

    // DFS visit table for canonical struct hashing
    uint32_t* dfs_visit_gen;
    uint32_t* dfs_visit_id;
    uint32_t dfs_gen;
    uint32_t dfs_next_id;
    uint32_t dfs_struct_count;

    // All recorded functions across corpus
    WfMcFnRec* fns;
    uint32_t fn_count;
    uint32_t fn_cap;

    // Reusable normalized body token byte buffer
    uint8_t* ntok_buf;
    uint32_t ntok_len;
    uint32_t ntok_cap;

    // Reusable dep buffer
    WfMkDep* tmp_deps;
    uint32_t tmp_dep_cnt;
    uint32_t tmp_dep_cap;
} WfMcState;

static WfMcState g_mc;

static void wf_mc_init_state(bool dump_payloads, FILE* dep_fp)
{
    memset(&g_mc, 0, sizeof(g_mc));
    g_mc.dump_payloads = dump_payloads;
    g_mc.dep_fp = dep_fp;
    g_mc.ref_seen_gen = (uint32_t*)calloc(BUSTER_WF_MAX_IDENTS + 16u, sizeof(uint32_t));
    g_mc.def_fn_gen = (uint32_t*)calloc(BUSTER_WF_MAX_IDENTS + 16u, sizeof(uint32_t));
    g_mc.layout_sid_gen = (uint32_t*)calloc(65536u, sizeof(uint32_t));
    g_mc.dfs_visit_gen = (uint32_t*)calloc(65536u, sizeof(uint32_t));
    g_mc.dfs_visit_id = (uint32_t*)calloc(65536u, sizeof(uint32_t));
}

static void wf_mc_free_state(void)
{
    for (uint32_t i = 0u; i < g_mc.fn_count; i += 1u)
    {
        free(g_mc.fns[i].snap_param_ids);
        free(g_mc.fns[i].snap_param_types);
        free(g_mc.fns[i].snap_refs);
        free(g_mc.fns[i].snap_cfields);
        free(g_mc.fns[i].snap_layout_sids);
        free(g_mc.fns[i].norm_tok_buf);
        free(g_mc.fns[i].deps);
        free(g_mc.fns[i].text_buf);
        free(g_mc.fns[i].rodata_buf);
        free(g_mc.fns[i].relocs);
    }
    free(g_mc.fns);
    free(g_mc.refs);
    free(g_mc.cfields);
    free(g_mc.ref_seen_gen);
    free(g_mc.def_fn_gen);
    free(g_mc.layout_sid_gen);
    free(g_mc.dfs_visit_gen);
    free(g_mc.dfs_visit_id);
    free(g_mc.ntok_buf);
    free(g_mc.tmp_deps);
    memset(&g_mc, 0, sizeof(g_mc));
}

static void wf_mc_ntok_append(const void* data, size_t n)
{
    if (!g_mc.dump_payloads) { return; }
    if (g_mc.ntok_len + n > g_mc.ntok_cap)
    {
        uint32_t nc = g_mc.ntok_cap == 0u ? 4096u : g_mc.ntok_cap * 2u;
        while (nc < g_mc.ntok_len + n) { nc *= 2u; }
        g_mc.ntok_buf = (uint8_t*)realloc(g_mc.ntok_buf, nc);
        g_mc.ntok_cap = nc;
    }
    memcpy(g_mc.ntok_buf + g_mc.ntok_len, data, n);
    g_mc.ntok_len += (uint32_t)n;
}

static void wf_mc_on_local_static(void)
{
    if (g_mc_active && g_mc_in_fn) { g_mc.cur_local_static_cnt += 1u; }
}

static void wf_mc_on_inline_asm(void)
{
    if (g_mc_active && g_mc_in_fn) { g_mc.cur_inline_asm_cnt += 1u; }
}

static void wf_mc_mark_layout_sid(uint32_t sid)
{
    if (sid == 0u || sid >= 65536u) { return; }
    if (g_mc.layout_sid_gen[sid] != g_mc.layout_gen)
    {
        g_mc.layout_sid_gen[sid] = g_mc.layout_gen;
        if (g_mc.layout_sid_cnt < 4096u)
        {
            g_mc.layout_sids_list[g_mc.layout_sid_cnt] = sid;
        }
        g_mc.layout_sid_cnt += 1u;
    }
}

static void wf_mc_on_layout_type(WfEngine* eng, uint32_t ty)
{
    if (!g_mc_active || !g_mc_in_fn) { return; }
    uint32_t guard = 0u;
    while ((ty & BUSTER_WF_TY_ARRAY) != 0u && wf_ty_arr_id(ty) != 0u && guard++ < 8u)
    {
        const uint32_t aid = wf_ty_arr_id(ty);
        if (aid <= eng->arr_count) { ty = eng->arr_info[aid].elem_type; }
        else { break; }
    }
    if ((ty & BUSTER_WF_TY_STRUCT) != 0u && (ty & BUSTER_WF_TY_PTR_MASK) == 0u)
    {
        const uint32_t sid = (ty & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT;
        wf_mc_mark_layout_sid(sid);
    }
}

static void wf_mc_on_member_lookup(WfEngine* eng, uint32_t sid, uint32_t fid, WfVal mf)
{
    if (!g_mc_active || !g_mc_in_fn || sid == 0u || fid == 0u) { return; }
    for (uint32_t i = 0u; i < g_mc.cfield_cnt; i += 1u)
    {
        if (g_mc.cfields[i].sid == sid && g_mc.cfields[i].fid == fid) { return; }
    }
    if (g_mc.cfield_cnt >= g_mc.cfield_cap)
    {
        g_mc.cfield_cap = g_mc.cfield_cap == 0u ? 64u : g_mc.cfield_cap * 2u;
        g_mc.cfields = (WfMcConsultedField*)realloc(g_mc.cfields, (size_t)g_mc.cfield_cap * sizeof(WfMcConsultedField));
    }
    const uint8_t* const sp = wf_ident_ptr(eng, fid);
    const uint32_t sl = eng->ident_str_len[fid];
    const uint32_t fty = wf_val_type(mf);
    const uint32_t bfm = wf_ty_is_bitfield(fty) ? ((wf_ty_bf_width(fty) << 8) | wf_ty_bf_off(fty)) : 0u;
    g_mc.cfields[g_mc.cfield_cnt++] = (WfMcConsultedField){
        .sid = sid,
        .fid = fid,
        .byte_off = (uint32_t)wf_val_disp(mf),
        .field_type = fty,
        .bf_meta = bfm,
        .fname = (const char*)sp,
        .flen = sl,
    };
}

static void wf_mc_hash_tok_slice(const WfEngine* eng, WfMcSha256* sha,
                                 const uint8_t* kinds, const uint32_t* datas,
                                 uint32_t start, uint32_t end, bool record_payload)
{
    for (uint32_t i = start; i < end; i += 1u)
    {
        const uint8_t k = kinds[i];
        const uint32_t d = datas[i];
        wf_mc_sha_u8(sha, k);
        if (record_payload) { wf_mc_ntok_append(&k, 1u); }
        if (k == WF_TOK_IDENT || k == WF_TOK_MACRO_IDENT)
        {
            const uint8_t* const sp = wf_ident_ptr(eng, d);
            const uint32_t sl = eng->ident_str_len[d];
            wf_mc_sha_u32(sha, sl);
            wf_mc_sha_update(sha, sp, sl);
            if (record_payload)
            {
                const uint16_t sl16 = (uint16_t)sl;
                wf_mc_ntok_append(&sl16, 2u);
                wf_mc_ntok_append(sp, sl);
            }
        }
        else if (k == WF_TOK_INT || k == WF_TOK_CHAR)
        {
            wf_mc_sha_u32(sha, d);
            if (record_payload) { wf_mc_ntok_append(&d, 4u); }
        }
        else if (k == WF_TOK_INT64)
        {
            const uint64_t v = d < eng->i64_count ? eng->i64_pool[d] : 0u;
            const uint32_t t = d < eng->i64_count ? eng->i64_type[d] : 0u;
            const uint8_t ll = d < eng->i64_count ? eng->i64_is_ll[d] : 0u;
            wf_mc_sha_u64(sha, v);
            wf_mc_sha_u32(sha, t);
            wf_mc_sha_u8(sha, ll);
            if (record_payload) { wf_mc_ntok_append(&v, 8u); wf_mc_ntok_append(&t, 4u); wf_mc_ntok_append(&ll, 1u); }
        }
        else if (k == WF_TOK_FLOAT)
        {
            const uint64_t v = d < eng->f64_count ? eng->f64_pool[d] : 0u;
            const uint8_t f32 = d < eng->f64_count ? eng->f64_is_f32[d] : 0u;
            wf_mc_sha_u64(sha, v);
            wf_mc_sha_u8(sha, f32);
            if (record_payload) { wf_mc_ntok_append(&v, 8u); wf_mc_ntok_append(&f32, 1u); }
        }
        else if (k == WF_TOK_STR)
        {
            uint32_t q = d;
            while (q < eng->src_arena_cap && eng->src[q] != '"') { q += 1u; }
            const uint64_t end_off = q < eng->src_arena_cap ? wf_scan_string(eng->src, q, eng->src_arena_cap) : (uint64_t)d;
            const uint32_t raw_len = end_off > (uint64_t)d ? (uint32_t)(end_off - (uint64_t)d) : 0u;
            wf_mc_sha_u32(sha, raw_len);
            if (raw_len > 0u) { wf_mc_sha_update(sha, eng->src + d, raw_len); }
            if (record_payload)
            {
                wf_mc_ntok_append(&raw_len, 4u);
                if (raw_len > 0u) { wf_mc_ntok_append(eng->src + d, raw_len); }
            }
        }
    }
}

static void wf_mc_hash_type(const WfEngine* eng, WfMcSha256* sha, uint32_t ty, bool whole_struct, uint32_t depth);

static void wf_mc_hash_struct(const WfEngine* eng, WfMcSha256* sha, uint32_t sid, bool whole_struct, uint32_t depth)
{
    if (sid == 0u || sid > eng->struct_count || sid >= 65536u || depth > 24u)
    {
        wf_mc_sha_u8(sha, 0xF0u);
        return;
    }
    const bool need_full = whole_struct || (g_mc.layout_sid_gen[sid] == g_mc.layout_gen);
    if (!need_full)
    {
        wf_mc_sha_u8(sha, 0xF5u);
        wf_mc_sha_u8(sha, eng->structs[sid].complete);
        return;
    }
    if (g_mc.dfs_visit_gen[sid] == g_mc.dfs_gen)
    {
        wf_mc_sha_u8(sha, 0xF1u);
        wf_mc_sha_u32(sha, g_mc.dfs_visit_id[sid]);
        return;
    }
    g_mc.dfs_visit_gen[sid] = g_mc.dfs_gen;
    const uint32_t vid = ++g_mc.dfs_next_id;
    g_mc.dfs_visit_id[sid] = vid;
    g_mc.dfs_struct_count += 1u;

    const WfStructInfo* const st = &eng->structs[sid];
    wf_mc_sha_u8(sha, 0xF3u);
    wf_mc_sha_u32(sha, st->size);
    wf_mc_sha_u32(sha, st->align);
    wf_mc_sha_u8(sha, st->complete);
    wf_mc_sha_u8(sha, (uint8_t)((st->is_vector ? 1u : 0u) | (st->has_overlap ? 2u : 0u)));
    if (st->is_vector)
    {
        wf_mc_hash_type(eng, sha, st->vec_elem_ty, whole_struct, depth + 1u);
    }
    uint32_t fi = st->first_field;
    uint32_t fguard = 0u;
    while (fi != 0u && fi <= eng->struct_field_count && fguard++ < 4096u)
    {
        const WfStructField f = eng->struct_fields[fi];
        wf_mc_sha_u8(sha, 0xF4u);
        if (f.field_id != 0u && f.field_id < BUSTER_WF_MAX_IDENTS)
        {
            const uint8_t* const sp = wf_ident_ptr(eng, f.field_id);
            const uint32_t sl = eng->ident_str_len[f.field_id];
            wf_mc_sha_u32(sha, sl);
            wf_mc_sha_update(sha, sp, sl);
        }
        else
        {
            wf_mc_sha_u32(sha, 0u);
        }
        wf_mc_sha_u32(sha, f.byte_off);
        wf_mc_sha_u32(sha, f.bf_meta);
        wf_mc_hash_type(eng, sha, f.field_type, whole_struct, depth + 1u);
        fi = f.next_field;
    }
    wf_mc_sha_u8(sha, 0xFEu);
}

static void wf_mc_hash_type(const WfEngine* eng, WfMcSha256* sha, uint32_t ty, bool whole_struct, uint32_t depth)
{
    if (depth > 24u)
    {
        wf_mc_sha_u8(sha, 0xE0u);
        return;
    }
    if ((ty & BUSTER_WF_TY_ARRAY) != 0u)
    {
        const uint32_t aid = wf_ty_arr_id(ty);
        wf_mc_sha_u8(sha, 0xE1u);
        wf_mc_sha_u32(sha, ty & ~(BUSTER_WF_TY_ID_MASK));
        if (aid != 0u && aid <= eng->arr_count)
        {
            const WfArrayInfo ai = eng->arr_info[aid];
            wf_mc_sha_u32(sha, ai.total_bytes);
            wf_mc_sha_u32(sha, ai.elem_stride);
            wf_mc_sha_u32(sha, ai.elem_count);
            wf_mc_hash_type(eng, sha, ai.elem_type, whole_struct, depth + 1u);
        }
        return;
    }
    if ((ty & BUSTER_WF_TY_STRUCT) != 0u)
    {
        const uint32_t sid = (ty & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT;
        wf_mc_sha_u8(sha, 0xE2u);
        wf_mc_sha_u32(sha, ty & ~(BUSTER_WF_TY_SID_MASK));
        wf_mc_hash_struct(eng, sha, sid, whole_struct, depth + 1u);
        return;
    }
    wf_mc_sha_u8(sha, 0xE3u);
    wf_mc_sha_u32(sha, ty & BUSTER_WF_TY_MASK);
}

static void wf_mc_hash_fn_sig(const WfEngine* eng, WfMcSha256* sha, uint32_t id, WfBind b, bool whole_struct)
{
    const uint32_t ret_ty = wf_val_type(b);
    const uint32_t sig_idx = wf_bind_fn_sig(b);
    const uint32_t p64 = wf_bind_fn_p64_mask(b);
    wf_mc_sha_u8(sha, 0xD1u);
    wf_mc_sha_u32(sha, p64);
    wf_mc_hash_type(eng, sha, ret_ty, whole_struct, 0u);
    if (sig_idx != 0u && sig_idx <= eng->fn_sig_count)
    {
        const WfFnSig* const s = &eng->fn_sigs[sig_idx];
        wf_mc_sha_u8(sha, s->nparams);
        wf_mc_sha_u8(sha, s->is_variadic ? 1u : 0u);
        for (uint32_t a = 0u; a < s->nparams; a += 1u)
        {
            const uint32_t pty = a < BUSTER_WF_SIG_INLINE_PARAMS
                                     ? s->param_types[a]
                                     : ((eng->fn_sig_ext_types != NULL &&
                                         (uint32_t)s->ext_off + (a - BUSTER_WF_SIG_INLINE_PARAMS) < eng->fn_sig_ext_used)
                                            ? eng->fn_sig_ext_types[(uint32_t)s->ext_off + (a - BUSTER_WF_SIG_INLINE_PARAMS)]
                                            : 2u);
            wf_mc_hash_type(eng, sha, pty, whole_struct, 0u);
        }
    }
    if (eng->fn_proto_idx != NULL && id < BUSTER_WF_MAX_IDENTS && eng->fn_proto_idx[id] != 0u)
    {
        const uint32_t pidx = eng->fn_proto_idx[id];
        if (pidx <= eng->lazy_proto_count && eng->lazy_protos != NULL)
        {
            const WfLazyProto lp = eng->lazy_protos[pidx];
            wf_mc_sha_u8(sha, 0xD2u);
            wf_mc_hash_tok_slice(eng, sha, eng->lazy_tok_k, eng->lazy_tok_d, lp.tok_off, lp.tok_off + lp.tok_len, false);
        }
    }
    if (eng->ident_asm_off != NULL && id < BUSTER_WF_MAX_IDENTS && eng->ident_asm_off[id] != 0u)
    {
        const char* const an = (const char*)(eng->str_pool + eng->ident_asm_off[id]);
        const uint32_t al = (uint32_t)strlen(an);
        wf_mc_sha_u8(sha, 0xD3u);
        wf_mc_sha_u32(sha, al);
        wf_mc_sha_update(sha, an, al);
    }
}

static int wf_mc_cmp_ref(const void* a, const void* b)
{
    const WfMcRefId* const x = (const WfMcRefId*)a;
    const WfMcRefId* const y = (const WfMcRefId*)b;
    const uint32_t m = x->slen < y->slen ? x->slen : y->slen;
    const int c = m > 0u ? memcmp(x->sp, y->sp, m) : 0;
    if (c != 0) { return c; }
    return (x->slen > y->slen) - (x->slen < y->slen);
}

static int wf_mc_cmp_cfield(const void* a, const void* b)
{
    const WfMcConsultedField* const x = (const WfMcConsultedField*)a;
    const WfMcConsultedField* const y = (const WfMcConsultedField*)b;
    const uint32_t m = x->flen < y->flen ? x->flen : y->flen;
    const int c = m > 0u ? memcmp(x->fname, y->fname, m) : 0;
    if (c != 0) { return c; }
    if (x->flen != y->flen) { return (x->flen > y->flen) - (x->flen < y->flen); }
    if (x->byte_off != y->byte_off) { return (x->byte_off > y->byte_off) - (x->byte_off < y->byte_off); }
    return (x->bf_meta > y->bf_meta) - (x->bf_meta < y->bf_meta);
}

static void wf_mc_fn_enter(WfEngine* eng, uint32_t fn_id, uint32_t ret_type,
                           uint32_t flags_nparams, uint32_t body_start, uint32_t body_end)
{
    if (!g_mc_active) { return; }
    const uint32_t nparams = flags_nparams >> 2;
    const WfTile* const tile = eng->tile;

    g_mc.cur_rodata_before = eng->rodata_used;
    g_mc.cur_data_before = eng->data_used;
    g_mc.cur_bss_before = eng->bss_used;
    g_mc.cur_tdata_before = eng->tdata_used;
    g_mc.cur_tbss_before = eng->tbss_used;
    g_mc.cur_data_reloc_before = eng->data_reloc_count;
    g_mc.cur_label_data_before = eng->label_data_fixup_count;
    g_mc.cur_local_static_cnt = 0u;
    g_mc.cur_inline_asm_cnt = 0u;
    g_mc.cfield_cnt = 0u;
    g_mc.layout_gen += 1u;
    g_mc.layout_sid_cnt = 0u;
    g_mc.cur_is_variadic = eng->fn_is_variadic;
    g_mc.cur_pragma_pack = eng->pragma_pack;

    uint32_t dyn_t = 0u;
    if (eng->emitting_deferred)
    {
        dyn_t = g_mc_cur_def_taint;
    }
    else
    {
        for (uint32_t i = body_start; i <= body_end && i < BUSTER_WF_TILE_MAX; i += 1u)
        {
            dyn_t |= tile->mc_taint[i];
        }
    }
    g_mc.cur_dyn_taint = dyn_t;

    const uint32_t np = nparams < BUSTER_WF_MAX_PARAMS ? nparams : BUSTER_WF_MAX_PARAMS;
    g_mc.cur_param_n = np;
    for (uint32_t a = 0u; a < np; a += 1u)
    {
        g_mc.cur_param_ids[a] = eng->cur_param_ids[a];
        g_mc.cur_param_types[a] = eng->cur_param_types[a];
    }

    g_mc_in_fn = true;
    wf_mc_on_layout_type(eng, ret_type);
    for (uint32_t a = 0u; a < np; a += 1u)
    {
        wf_mc_on_layout_type(eng, g_mc.cur_param_types[a]);
    }

    // Collect distinct non-local identifier references BEFORE parameter/local binding
    g_mc.ref_gen += 1u;
    g_mc.ref_cnt = 0u;
    for (uint32_t a = 0u; a < np; a += 1u)
    {
        const uint32_t pid = g_mc.cur_param_ids[a];
        if (pid != 0u && pid < BUSTER_WF_MAX_IDENTS) { g_mc.ref_seen_gen[pid] = g_mc.ref_gen; }
    }

    const uint8_t* const kinds = tile->kind;
    const uint32_t* const datas = tile->data;
    for (uint32_t i = body_start + 1u; i < body_end; i += 1u)
    {
        if (kinds[i] != WF_TOK_IDENT) { continue; }
        const uint32_t id = datas[i];
        if (id == 0u || id >= BUSTER_WF_MAX_IDENTS) { continue; }
        const uint8_t prev_k = kinds[i - 1u];
        if (prev_k == WF_TOK_DOT || prev_k == WF_TOK_ARROW) { continue; }
        const bool is_stag = (prev_k == WF_TOK_KW_STRUCT || prev_k == WF_TOK_KW_UNION);
        const bool is_etag = (prev_k == WF_TOK_KW_ENUM);

        if (is_stag || is_etag)
        {
            bool found = false;
            for (uint32_t r = 0u; r < g_mc.ref_cnt; r += 1u)
            {
                if (g_mc.refs[r].id == id)
                {
                    if (is_stag) { g_mc.refs[r].is_tag_ref = 1u; g_mc.refs[r].snap_tag_sid = eng->tag_struct_id[id]; }
                    if (is_etag) { g_mc.refs[r].is_enum_tag_ref = 1u; g_mc.refs[r].snap_tag_sid = eng->tag_struct_id[id]; }
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                if (g_mc.ref_cnt >= g_mc.ref_cap)
                {
                    g_mc.ref_cap = g_mc.ref_cap == 0u ? 128u : g_mc.ref_cap * 2u;
                    g_mc.refs = (WfMcRefId*)realloc(g_mc.refs, (size_t)g_mc.ref_cap * sizeof(WfMcRefId));
                }
                g_mc.refs[g_mc.ref_cnt++] = (WfMcRefId){
                    .id = id,
                    .snap_bind = 0u,
                    .snap_tag_sid = eng->tag_struct_id[id],
                    .is_tag_ref = is_stag ? 1u : 0u,
                    .is_enum_tag_ref = is_etag ? 1u : 0u,
                    .sp = (const char*)wf_ident_ptr(eng, id),
                    .slen = eng->ident_str_len[id],
                };
            }
            continue;
        }

        if (g_mc.ref_seen_gen[id] == g_mc.ref_gen) { continue; }
        g_mc.ref_seen_gen[id] = g_mc.ref_gen;
        const WfBind b = eng->binds[id];
        if (b == 0u) { continue; }
        if (g_mc.ref_cnt >= g_mc.ref_cap)
        {
            g_mc.ref_cap = g_mc.ref_cap == 0u ? 128u : g_mc.ref_cap * 2u;
            g_mc.refs = (WfMcRefId*)realloc(g_mc.refs, (size_t)g_mc.ref_cap * sizeof(WfMcRefId));
        }
        g_mc.refs[g_mc.ref_cnt++] = (WfMcRefId){
            .id = id,
            .snap_bind = b,
            .snap_tag_sid = 0u,
            .is_tag_ref = 0u,
            .is_enum_tag_ref = 0u,
            .sp = (const char*)wf_ident_ptr(eng, id),
            .slen = eng->ident_str_len[id],
        };
    }

    for (uint32_t r = 0u; r < g_mc.ref_cnt; r += 1u)
    {
        const WfBind b = g_mc.refs[r].snap_bind;
        if (b != 0u && !wf_bind_is_fast(b) && wf_bind_sym_kind(b) == WF_SYM_FUNC)
        {
            wf_mc_on_layout_type(eng, wf_val_type(b));
            const uint32_t sig_idx = wf_bind_fn_sig(b);
            if (sig_idx != 0u && sig_idx <= eng->fn_sig_count)
            {
                const WfFnSig* const s = &eng->fn_sigs[sig_idx];
                for (uint32_t a = 0u; a < s->nparams; a += 1u)
                {
                    const uint32_t pty = a < BUSTER_WF_SIG_INLINE_PARAMS
                                             ? s->param_types[a]
                                             : ((eng->fn_sig_ext_types != NULL &&
                                                 (uint32_t)s->ext_off + (a - BUSTER_WF_SIG_INLINE_PARAMS) < eng->fn_sig_ext_used)
                                                    ? eng->fn_sig_ext_types[(uint32_t)s->ext_off + (a - BUSTER_WF_SIG_INLINE_PARAMS)]
                                                    : 2u);
                    wf_mc_on_layout_type(eng, pty);
                }
            }
        }
    }

    if (g_mc.fn_count >= g_mc.fn_cap)
    {
        g_mc.fn_cap = g_mc.fn_cap == 0u ? 4096u : g_mc.fn_cap * 2u;
        g_mc.fns = (WfMcFnRec*)realloc(g_mc.fns, (size_t)g_mc.fn_cap * sizeof(WfMcFnRec));
    }
    const uint32_t idx = g_mc.fn_count++;
    g_mc.cur_fn_idx = idx;
    WfMcFnRec* const rec = &g_mc.fns[idx];
    memset(rec, 0, sizeof(*rec));
    rec->fn_idx = idx;
    rec->tu_idx = g_mc.cur_tu_idx;
    rec->fn_id = fn_id;
    rec->ret_type = ret_type;
    rec->flags_nparams = flags_nparams;
    rec->body_toks = body_end - body_start;
    rec->is_static = (flags_nparams & 1u) != 0u ? 1u : 0u;
    rec->is_deferred = eng->emitting_deferred ? 1u : 0u;
    rec->is_variadic = g_mc.cur_is_variadic ? 1u : 0u;
    rec->nparams = np;
    rec->pragma_pack = g_mc.cur_pragma_pack;
    rec->rodata_start = g_mc.cur_rodata_before;
    {
        const uint8_t* const sp = wf_ident_ptr(eng, fn_id);
        uint32_t sl = eng->ident_str_len[fn_id];
        if (sl >= sizeof(rec->fn_name)) { sl = (uint32_t)sizeof(rec->fn_name) - 1u; }
        memcpy(rec->fn_name, sp, sl);
        rec->fn_name[sl] = '\0';
    }
    if (np > 0u)
    {
        rec->snap_param_ids = (uint32_t*)malloc((size_t)np * sizeof(uint32_t));
        rec->snap_param_types = (uint32_t*)malloc((size_t)np * sizeof(uint32_t));
        memcpy(rec->snap_param_ids, g_mc.cur_param_ids, (size_t)np * sizeof(uint32_t));
        memcpy(rec->snap_param_types, g_mc.cur_param_types, (size_t)np * sizeof(uint32_t));
    }

    // Hash H_body now while tile->kind/data is live!
    WfMcSha256 sha_body;
    wf_mc_sha_init(&sha_body);
    g_mc.ntok_len = 0u;
    wf_mc_hash_tok_slice(eng, &sha_body, tile->kind, tile->data, body_start, body_end + 1u, g_mc.dump_payloads);
    wf_mc_sha_final128(&sha_body, &rec->h_body_lo, &rec->h_body_hi);

    if (g_mc.dump_payloads && g_mc.ntok_len > 0u)
    {
        rec->norm_tok_buf = (uint8_t*)malloc(g_mc.ntok_len);
        memcpy(rec->norm_tok_buf, g_mc.ntok_buf, g_mc.ntok_len);
        rec->norm_tok_len = g_mc.ntok_len;
    }
}

static void wf_mc_fn_after_pop(WfEngine* eng, uint32_t fn_id, uint32_t ret_type,
                               uint32_t flags_nparams, uint32_t body_start, uint32_t body_end,
                               uint32_t mops_delta)
{
    (void)fn_id; (void)ret_type; (void)flags_nparams; (void)body_start; (void)body_end;
    if (!g_mc_active) { return; }
    g_mc_in_fn = false;

    WfMcFnRec* const rec = &g_mc.fns[g_mc.cur_fn_idx];
    rec->mops = mops_delta;
    rec->rodata_bytes = eng->rodata_used >= g_mc.cur_rodata_before ? (eng->rodata_used - g_mc.cur_rodata_before) : 0u;
    const uint32_t d_data = eng->data_used >= g_mc.cur_data_before ? (eng->data_used - g_mc.cur_data_before) : 0u;
    const uint32_t d_bss = eng->bss_used >= g_mc.cur_bss_before ? (eng->bss_used - g_mc.cur_bss_before) : 0u;
    const uint32_t d_tdata = eng->tdata_used >= g_mc.cur_tdata_before ? (eng->tdata_used - g_mc.cur_tdata_before) : 0u;
    const uint32_t d_tbss = eng->tbss_used >= g_mc.cur_tbss_before ? (eng->tbss_used - g_mc.cur_tbss_before) : 0u;
    rec->local_static_bytes = d_data + d_bss + d_tdata + d_tbss;
    rec->local_static_cnt = g_mc.cur_local_static_cnt;
    rec->data_reloc_delta = eng->data_reloc_count >= g_mc.cur_data_reloc_before ? (eng->data_reloc_count - g_mc.cur_data_reloc_before) : 0u;
    rec->label_data_delta = eng->label_data_fixup_count >= g_mc.cur_label_data_before ? (eng->label_data_fixup_count - g_mc.cur_label_data_before) : 0u;

    uint32_t tf = g_mc.cur_dyn_taint;
    if (rec->local_static_cnt > 0u || rec->local_static_bytes > 0u || rec->data_reloc_delta > 0u) { tf |= MC_TAINT_LOCAL_STATIC; }
    if (rec->rodata_bytes > 0u) { tf |= MC_TAINT_RODATA; }
    if (g_mc.cur_inline_asm_cnt > 0u) { tf |= MC_TAINT_INLINE_ASM; }
    if (rec->label_data_delta > 0u) { tf |= MC_TAINT_LABEL_DATA; }
    rec->taint_flags = tf;

    // Refresh snap_bind after lowering and save refs, cfields, layout_sids for post-.o deterministic hashing!
    if (g_mc.ref_cnt > 0u)
    {
        for (uint32_t r = 0u; r < g_mc.ref_cnt; r += 1u)
        {
            if (g_mc.refs[r].snap_bind != 0u && eng->binds[g_mc.refs[r].id] != 0u)
            {
                g_mc.refs[r].snap_bind = eng->binds[g_mc.refs[r].id];
            }
            if (g_mc.refs[r].is_tag_ref && eng->tag_struct_id[g_mc.refs[r].id] != 0u)
            {
                g_mc.refs[r].snap_tag_sid = eng->tag_struct_id[g_mc.refs[r].id];
            }
        }
        if (g_mc.ref_cnt > 1u) { qsort(g_mc.refs, g_mc.ref_cnt, sizeof(WfMcRefId), wf_mc_cmp_ref); }
        rec->snap_refs = (WfMcRefId*)malloc((size_t)g_mc.ref_cnt * sizeof(WfMcRefId));
        memcpy(rec->snap_refs, g_mc.refs, (size_t)g_mc.ref_cnt * sizeof(WfMcRefId));
        rec->snap_ref_cnt = g_mc.ref_cnt;
    }
    if (g_mc.cfield_cnt > 0u)
    {
        if (g_mc.cfield_cnt > 1u) { qsort(g_mc.cfields, g_mc.cfield_cnt, sizeof(WfMcConsultedField), wf_mc_cmp_cfield); }
        rec->snap_cfields = (WfMcConsultedField*)malloc((size_t)g_mc.cfield_cnt * sizeof(WfMcConsultedField));
        memcpy(rec->snap_cfields, g_mc.cfields, (size_t)g_mc.cfield_cnt * sizeof(WfMcConsultedField));
        rec->snap_cfield_cnt = g_mc.cfield_cnt;
    }
    const uint32_t lcnt = g_mc.layout_sid_cnt < 4096u ? g_mc.layout_sid_cnt : 4096u;
    if (lcnt > 0u)
    {
        rec->snap_layout_sids = (uint32_t*)malloc((size_t)lcnt * sizeof(uint32_t));
        memcpy(rec->snap_layout_sids, g_mc.layout_sids_list, (size_t)lcnt * sizeof(uint32_t));
        rec->snap_layout_cnt = lcnt;
    }
}

static void wf_mc_fn_after_sym(WfEngine* eng, uint32_t fn_id)
{
    if (!g_mc_active) { return; }
    g_mc.fns[g_mc.cur_fn_idx].sym_idx = eng->ident_sym_idx[fn_id];
}

static int wf_mc_cmp_reloc_off(const void* a, const void* b)
{
    const WfObjReloc* const x = (const WfObjReloc*)a;
    const WfObjReloc* const y = (const WfObjReloc*)b;
    return (x->offset > y->offset) - (x->offset < y->offset);
}

// Called AFTER wf_mc_write_tu_obj has already written the 100% stock-identical .o file!
// Materializes all remaining lazy structs so every struct hashes deterministically as laid-out 0xF3
// (zero tile-boundary 0xF2 vs 0xF3 artifacts!).
static void wf_mc_tu_finish(WfEngine* eng, uint32_t tu_idx, const char* tu_path)
{
    if (!g_mc_active) { return; }
    const char* base = strrchr(tu_path, '/');
    base = base != NULL ? base + 1 : tu_path;
    size_t blen = strlen(base);
    if (blen >= sizeof(g_mc.fns[0].tu_base)) { blen = sizeof(g_mc.fns[0].tu_base) - 1u; }

    // Materialize every remaining lazy struct (safe: .o file is already written!)
    for (uint32_t sid = 1u; sid <= eng->struct_count && !eng->failed; sid += 1u)
    {
        if (eng->structs[sid].has_lazy)
        {
            wf_materialize_struct_cold(eng, sid);
        }
    }

    // Build deferred function ID lookup for this TU
    g_mc.def_tu_gen += 1u;
    if (eng->inl_defs != NULL && eng->inl_def_count > 0u)
    {
        const WfDeferredInline* const defs = (const WfDeferredInline*)eng->inl_defs;
        for (uint32_t i = 0u; i < eng->inl_def_count; i += 1u)
        {
            const uint32_t did = defs[i].name_id;
            if (did < BUSTER_WF_MAX_IDENTS) { g_mc.def_fn_gen[did] = g_mc.def_tu_gen; }
        }
    }

    // Sort a copy of eng->relocs by offset
    const uint32_t rcnt = eng->reloc_count;
    WfObjReloc* rsorted = NULL;
    if (rcnt > 0u)
    {
        rsorted = (WfObjReloc*)malloc((size_t)rcnt * sizeof(WfObjReloc));
        memcpy(rsorted, eng->relocs, (size_t)rcnt * sizeof(WfObjReloc));
        qsort(rsorted, rcnt, sizeof(WfObjReloc), wf_mc_cmp_reloc_off);
    }

    for (uint32_t i = g_mc.tu_fn_start; i < g_mc.fn_count; i += 1u)
    {
        WfMcFnRec* const rec = &g_mc.fns[i];
        rec->tu_idx = tu_idx;
        memcpy(rec->tu_base, base, blen);
        rec->tu_base[blen] = '\0';

        // Restore this function's layout_sids set for field-mode hashing
        g_mc.layout_gen += 1u;
        for (uint32_t li = 0u; li < rec->snap_layout_cnt; li += 1u)
        {
            const uint32_t lsid = rec->snap_layout_sids[li];
            if (lsid < 65536u) { g_mc.layout_sid_gen[lsid] = g_mc.layout_gen; }
        }

        // Compute H_sig (whole and field)
        WfMcSha256 sha_sig_w, sha_sig_f;
        wf_mc_sha_init(&sha_sig_w);
        wf_mc_sha_init(&sha_sig_f);
        for (uint32_t pass = 0u; pass < 2u; pass += 1u)
        {
            const bool whole = (pass == 0u);
            WfMcSha256* const sh = whole ? &sha_sig_w : &sha_sig_f;
            g_mc.dfs_gen += 1u;
            g_mc.dfs_next_id = 0u;
            g_mc.dfs_struct_count = 0u;
            wf_mc_sha_u8(sh, (uint8_t)((rec->flags_nparams & 1u) | (rec->is_variadic ? 2u : 0u) | (rec->fn_id == eng->main_ident_id ? 4u : 0u)));
            wf_mc_sha_u8(sh, (uint8_t)rec->pragma_pack);
            wf_mc_sha_u32(sh, rec->nparams);
            if (eng->ident_asm_off != NULL && rec->fn_id < BUSTER_WF_MAX_IDENTS && eng->ident_asm_off[rec->fn_id] != 0u)
            {
                const char* const an = (const char*)(eng->str_pool + eng->ident_asm_off[rec->fn_id]);
                wf_mc_sha_update(sh, an, strlen(an));
            }
            wf_mc_hash_type(eng, sh, rec->ret_type, whole, 0u);
            for (uint32_t a = 0u; a < rec->nparams; a += 1u)
            {
                const uint32_t pid = rec->snap_param_ids[a];
                if (pid != 0u && pid < BUSTER_WF_MAX_IDENTS)
                {
                    const uint8_t* const sp = wf_ident_ptr(eng, pid);
                    const uint32_t sl = eng->ident_str_len[pid];
                    wf_mc_sha_u32(sh, sl);
                    wf_mc_sha_update(sh, sp, sl);
                }
                else
                {
                    wf_mc_sha_u32(sh, 0u);
                }
                wf_mc_hash_type(eng, sh, rec->snap_param_types[a], whole, 0u);
            }
        }
        wf_mc_sha_final128(&sha_sig_w, &rec->h_sig_lo, &rec->h_sig_hi);
        uint64_t h_sig_f_lo = 0u, h_sig_f_hi = 0u;
        wf_mc_sha_final128(&sha_sig_f, &h_sig_f_lo, &h_sig_f_hi);

        // Compute H_merkle_whole and H_merkle_field
        WfMcSha256 sha_w, sha_f;
        wf_mc_sha_init(&sha_w);
        wf_mc_sha_init(&sha_f);
        wf_mc_sha_u64(&sha_w, rec->h_body_lo); wf_mc_sha_u64(&sha_w, rec->h_body_hi);
        wf_mc_sha_u64(&sha_w, rec->h_sig_lo);  wf_mc_sha_u64(&sha_w, rec->h_sig_hi);
        wf_mc_sha_u64(&sha_f, rec->h_body_lo); wf_mc_sha_u64(&sha_f, rec->h_body_hi);
        wf_mc_sha_u64(&sha_f, h_sig_f_lo);     wf_mc_sha_u64(&sha_f, h_sig_f_hi);

        uint32_t n_callees = 0u, n_def_callees = 0u, n_typedefs = 0u, n_globals = 0u, n_enums = 0u;
        g_mc.tmp_dep_cnt = 0u;

        for (uint32_t pass = 0u; pass < 2u; pass += 1u)
        {
            const bool whole = (pass == 0u);
            WfMcSha256* const sh = whole ? &sha_w : &sha_f;
            g_mc.dfs_gen += 1u;
            g_mc.dfs_next_id = 0u;
            g_mc.dfs_struct_count = 0u;
            wf_mc_hash_type(eng, sh, rec->ret_type, whole, 0u);
            for (uint32_t a = 0u; a < rec->nparams; a += 1u)
            {
                wf_mc_hash_type(eng, sh, rec->snap_param_types[a], whole, 0u);
            }

            for (uint32_t r = 0u; r < rec->snap_ref_cnt; r += 1u)
            {
                const WfMcRefId* const rf = &rec->snap_refs[r];
                const WfBind cur_b = rf->snap_bind;

                WfMcSha256 dep_sha;
                if (whole && g_mc.dump_payloads) { wf_mc_sha_init(&dep_sha); }

                wf_mc_sha_u8(sh, 0xA0u);
                wf_mc_sha_u32(sh, rf->slen);
                wf_mc_sha_update(sh, rf->sp, rf->slen);
                if (whole && g_mc.dump_payloads) { wf_mc_sha_update(&dep_sha, rf->sp, rf->slen); }

                uint16_t dkind = 0u;
                if (cur_b != 0u)
                {
                    if (wf_bind_is_fast(cur_b))
                    {
                        const int32_t ev = wf_val_disp(cur_b);
                        const uint32_t ety = wf_val_type(cur_b);
                        wf_mc_sha_u8(sh, 0xA1u);
                        wf_mc_sha_u32(sh, (uint32_t)ev);
                        wf_mc_sha_u32(sh, ety);
                        if (whole) { n_enums += 1u; dkind = 1u; if (g_mc.dump_payloads) { wf_mc_sha_u32(&dep_sha, (uint32_t)ev); } }
                    }
                    else
                    {
                        const uint32_t sk = wf_bind_sym_kind(cur_b);
                        wf_mc_sha_u8(sh, (uint8_t)(0xB0u + sk));
                        if (sk == WF_SYM_FUNC)
                        {
                            wf_mc_hash_fn_sig(eng, sh, rf->id, cur_b, whole);
                            if (whole)
                            {
                                n_callees += 1u;
                                dkind = 2u;
                                if (rf->id < BUSTER_WF_MAX_IDENTS && g_mc.def_fn_gen[rf->id] == g_mc.def_tu_gen)
                                {
                                    n_def_callees += 1u;
                                }
                                if (g_mc.dump_payloads) { wf_mc_hash_fn_sig(eng, &dep_sha, rf->id, cur_b, true); }
                            }
                        }
                        else if (sk == WF_SYM_TYPEDEF)
                        {
                            const uint32_t tty = wf_val_type(cur_b);
                            const uint8_t tex = (eng->ident_ty_extra != NULL && rf->id < BUSTER_WF_MAX_IDENTS) ? eng->ident_ty_extra[rf->id] : 0u;
                            wf_mc_sha_u8(sh, tex);
                            wf_mc_hash_type(eng, sh, tty, whole, 0u);
                            if (whole)
                            {
                                n_typedefs += 1u;
                                dkind = 3u;
                                if (g_mc.dump_payloads) { wf_mc_sha_u8(&dep_sha, tex); wf_mc_sha_u32(&dep_sha, tty); }
                            }
                        }
                        else
                        {
                            const uint32_t gty = wf_val_type(cur_b);
                            wf_mc_hash_type(eng, sh, gty, whole, 0u);
                            if (eng->ident_asm_off != NULL && rf->id < BUSTER_WF_MAX_IDENTS && eng->ident_asm_off[rf->id] != 0u)
                            {
                                const char* const an = (const char*)(eng->str_pool + eng->ident_asm_off[rf->id]);
                                wf_mc_sha_update(sh, an, strlen(an));
                            }
                            if (whole)
                            {
                                n_globals += 1u;
                                dkind = 4u;
                                if (g_mc.dump_payloads) { wf_mc_sha_u32(&dep_sha, gty); }
                            }
                        }
                    }
                }
                if (rf->is_tag_ref)
                {
                    const uint32_t sid = rf->snap_tag_sid != 0u ? rf->snap_tag_sid : eng->tag_struct_id[rf->id];
                    wf_mc_sha_u8(sh, 0xC1u);
                    wf_mc_hash_struct(eng, sh, sid, whole, 0u);
                    if (whole && dkind == 0u) { dkind = 5u; }
                }
                if (rf->is_enum_tag_ref)
                {
                    const uint32_t et = eng->tag_struct_id[rf->id];
                    wf_mc_sha_u8(sh, 0xC2u);
                    wf_mc_sha_u32(sh, et & UINT32_C(0xc0000000));
                    if (whole && dkind == 0u) { dkind = 6u; }
                }
                if (whole && g_mc.dump_payloads)
                {
                    uint64_t dlo = 0u, dhi = 0u;
                    wf_mc_sha_final128(&dep_sha, &dlo, &dhi);
                    if (g_mc.tmp_dep_cnt >= g_mc.tmp_dep_cap)
                    {
                        g_mc.tmp_dep_cap = g_mc.tmp_dep_cap == 0u ? 128u : g_mc.tmp_dep_cap * 2u;
                        g_mc.tmp_deps = (WfMkDep*)realloc(g_mc.tmp_deps, (size_t)g_mc.tmp_dep_cap * sizeof(WfMkDep));
                    }
                    g_mc.tmp_deps[g_mc.tmp_dep_cnt++] = (WfMkDep){
                        .env_digest_lo = dlo,
                        .sym_id_key = rf->id,
                        .dep_kind = dkind,
                        .flags = 0u,
                    };
                }
            }
            if (whole) { rec->n_structs = g_mc.dfs_struct_count; }
        }

        // Field-mode consulted fields
        wf_mc_sha_u32(&sha_f, rec->snap_cfield_cnt);
        for (uint32_t ci = 0u; ci < rec->snap_cfield_cnt; ci += 1u)
        {
            const WfMcConsultedField* const cf = &rec->snap_cfields[ci];
            wf_mc_sha_u8(&sha_f, 0xCCu);
            wf_mc_sha_u32(&sha_f, cf->flen);
            wf_mc_sha_update(&sha_f, cf->fname, cf->flen);
            wf_mc_sha_u32(&sha_f, cf->byte_off);
            wf_mc_sha_u32(&sha_f, cf->bf_meta);
            wf_mc_hash_type(eng, &sha_f, cf->field_type, false, 0u);
        }

        wf_mc_sha_final128(&sha_w, &rec->h_whole_lo, &rec->h_whole_hi);
        wf_mc_sha_final128(&sha_f, &rec->h_field_lo, &rec->h_field_hi);

        rec->n_callees = n_callees;
        rec->n_deferred_callees = n_def_callees;
        rec->n_typedefs = n_typedefs;
        rec->n_globals = n_globals;
        rec->n_enums = n_enums;
        rec->n_consulted_fields = rec->snap_cfield_cnt;
        rec->n_layout_structs = rec->snap_layout_cnt;
        if (n_def_callees > 0u) { rec->taint_flags |= MC_TAINT_DEFERRED_REF; }

        if (g_mc.dump_payloads && g_mc.tmp_dep_cnt > 0u)
        {
            rec->deps = (WfMkDep*)malloc((size_t)g_mc.tmp_dep_cnt * sizeof(WfMkDep));
            memcpy(rec->deps, g_mc.tmp_deps, (size_t)g_mc.tmp_dep_cnt * sizeof(WfMkDep));
            rec->dep_cnt = g_mc.tmp_dep_cnt;
        }

        if (g_mc.dep_fp != NULL)
        {
            fprintf(g_mc.dep_fp, "%u\t%u\t%s\t", rec->fn_idx, rec->tu_idx, rec->fn_name);
            uint32_t printed = 0u;
            for (uint32_t r = 0u; r < rec->snap_ref_cnt; r += 1u)
            {
                const WfMcRefId* const rf = &rec->snap_refs[r];
                const WfBind b = rf->snap_bind;
                char tag = 0;
                if (rf->is_tag_ref) { tag = 'S'; }
                else if (b != 0u && wf_bind_is_fast(b)) { tag = 'E'; }
                else if (b != 0u)
                {
                    const uint32_t sk = wf_bind_sym_kind(b);
                    if (sk == WF_SYM_FUNC) { tag = 'C'; }
                    else if (sk == WF_SYM_TYPEDEF) { tag = 'T'; }
                    else { tag = 'G'; }
                }
                if (tag != 0)
                {
                    if (printed++ > 0u) { fputc(',', g_mc.dep_fp); }
                    fprintf(g_mc.dep_fp, "%c:%.*s", tag, (int)rf->slen, rf->sp);
                }
            }
            fputc('\n', g_mc.dep_fp);
        }

        // Exact text offset/size and relocs
        if (rec->sym_idx != 0u && rec->sym_idx < eng->sym_count)
        {
            rec->text_off = eng->syms[rec->sym_idx].value;
            rec->text_bytes = eng->syms[rec->sym_idx].size;
        }
        const uint32_t lo_off = rec->text_off;
        const uint32_t hi_off = rec->text_off + rec->text_bytes;
        uint32_t lo = 0u, hi = rcnt;
        while (lo < hi)
        {
            const uint32_t mid = lo + ((hi - lo) >> 1);
            if (rsorted[mid].offset < lo_off) { lo = mid + 1u; }
            else { hi = mid; }
        }
        uint32_t r_end = lo;
        while (r_end < rcnt && rsorted[r_end].offset < hi_off) { r_end += 1u; }
        const uint32_t fn_rcnt = r_end - lo;
        rec->reloc_cnt = fn_rcnt;

        if (g_mc.dump_payloads)
        {
            if (rec->text_bytes > 0u && rec->text_off + rec->text_bytes <= eng->text_used)
            {
                rec->text_buf = (uint8_t*)malloc(rec->text_bytes);
                memcpy(rec->text_buf, eng->text + rec->text_off, rec->text_bytes);
            }
            if (rec->rodata_bytes > 0u && rec->rodata_start + rec->rodata_bytes <= eng->rodata_used)
            {
                rec->rodata_buf = (uint8_t*)malloc(rec->rodata_bytes);
                memcpy(rec->rodata_buf, eng->rodata + rec->rodata_start, rec->rodata_bytes);
            }
            if (fn_rcnt > 0u)
            {
                rec->relocs = (WfMkReloc*)malloc((size_t)fn_rcnt * sizeof(WfMkReloc));
            }
        }
        for (uint32_t k = 0u; k < fn_rcnt; k += 1u)
        {
            const WfObjReloc r = rsorted[lo + k];
            uint32_t tslot = 0u;
            int32_t radd = r.addend;
            if ((r.sym_idx & UINT32_C(0x80000000)) != 0u)
            {
                const uint32_t sh = r.sym_idx & UINT32_C(0x7fffffff);
                if (sh == BUSTER_WF_SH_RODATA)
                {
                    rec->rodata_reloc_cnt += 1u;
                    tslot = UINT32_C(0x80000000) | BUSTER_WF_SH_RODATA;
                    radd = r.addend - (int32_t)rec->rodata_start;
                }
                else
                {
                    rec->sym_reloc_cnt += 1u;
                    tslot = r.sym_idx;
                }
            }
            else
            {
                if (r.type == 22u || r.type == 23u) { rec->tls_reloc_cnt += 1u; }
                else { rec->sym_reloc_cnt += 1u; }
                tslot = r.sym_idx;
            }
            if (g_mc.dump_payloads)
            {
                rec->relocs[k] = (WfMkReloc){
                    .rel_off = r.offset - rec->text_off,
                    .rtype = r.type,
                    .addend = radd,
                    .target_slot = tslot,
                };
            }
        }

        // Free per-TU temporary snapshot arrays immediately
        free(rec->snap_param_ids);   rec->snap_param_ids = NULL;
        free(rec->snap_param_types); rec->snap_param_types = NULL;
        free(rec->snap_refs);        rec->snap_refs = NULL;
        free(rec->snap_cfields);     rec->snap_cfields = NULL;
        free(rec->snap_layout_sids); rec->snap_layout_sids = NULL;
    }
    free(rsorted);
    g_mc.tu_fn_start = g_mc.fn_count;
}

static void wf_mc_write_outputs(const char* tsv_path, const char* payload_path)
{
    if (tsv_path != NULL && strcmp(tsv_path, "none") != 0)
    {
        FILE* const f = fopen(tsv_path, "w");
        if (f != NULL)
        {
            fprintf(f, "fn_idx\ttu_idx\ttu_base\tfn_name\tis_static\tis_deferred\tis_variadic\tnparams\tpragma_pack\t"
                       "body_toks\tmops\ttext_bytes\treloc_cnt\trodata_relocs\tsym_relocs\ttls_relocs\t"
                       "rodata_bytes\tlocal_static_bytes\tlocal_static_cnt\tdata_reloc_delta\tlabel_data_delta\t"
                       "n_callees\tn_deferred_callees\tn_structs\tn_consulted_fields\tn_layout_structs\t"
                       "n_typedefs\tn_globals\tn_enums\ttaint_flags\t"
                       "h_body\th_sig\th_merkle_whole\th_merkle_field\n");
            for (uint32_t i = 0u; i < g_mc.fn_count; i += 1u)
            {
                const WfMcFnRec* const r = &g_mc.fns[i];
                fprintf(f, "%u\t%u\t%s\t%s\t%u\t%u\t%u\t%u\t%u\t"
                           "%u\t%u\t%u\t%u\t%u\t%u\t%u\t"
                           "%u\t%u\t%u\t%u\t%u\t"
                           "%u\t%u\t%u\t%u\t%u\t"
                           "%u\t%u\t%u\t0x%03x\t"
                           "%016llx%016llx\t%016llx%016llx\t%016llx%016llx\t%016llx%016llx\n",
                        r->fn_idx, r->tu_idx, r->tu_base, r->fn_name, r->is_static, r->is_deferred, r->is_variadic,
                        r->nparams, r->pragma_pack,
                        r->body_toks, r->mops, r->text_bytes, r->reloc_cnt, r->rodata_reloc_cnt, r->sym_reloc_cnt, r->tls_reloc_cnt,
                        r->rodata_bytes, r->local_static_bytes, r->local_static_cnt, r->data_reloc_delta, r->label_data_delta,
                        r->n_callees, r->n_deferred_callees, r->n_structs, r->n_consulted_fields, r->n_layout_structs,
                        r->n_typedefs, r->n_globals, r->n_enums, r->taint_flags,
                        (unsigned long long)r->h_body_lo, (unsigned long long)r->h_body_hi,
                        (unsigned long long)r->h_sig_lo, (unsigned long long)r->h_sig_hi,
                        (unsigned long long)r->h_whole_lo, (unsigned long long)r->h_whole_hi,
                        (unsigned long long)r->h_field_lo, (unsigned long long)r->h_field_hi);
            }
            fclose(f);
        }
    }

    if (g_mc.dump_payloads && payload_path != NULL && strcmp(payload_path, "none") != 0)
    {
        FILE* const pf = fopen(payload_path, "wb");
        if (pf != NULL)
        {
            const WfMkFileHdr fhdr = {
                .magic = 0x4B4D4657u,
                .version = 2u,
                .fn_count = g_mc.fn_count,
                .pad = 0u,
            };
            fwrite(&fhdr, sizeof(fhdr), 1u, pf);
            for (uint32_t i = 0u; i < g_mc.fn_count; i += 1u)
            {
                const WfMcFnRec* const r = &g_mc.fns[i];
                const WfMkFnHdr h = {
                    .fn_idx = r->fn_idx,
                    .tu_idx = r->tu_idx,
                    .body_toks = r->body_toks,
                    .norm_tok_bytes = r->norm_tok_len,
                    .dep_cnt = r->dep_cnt,
                    .text_bytes = r->text_buf != NULL ? r->text_bytes : 0u,
                    .rodata_bytes = r->rodata_buf != NULL ? r->rodata_bytes : 0u,
                    .reloc_cnt = r->relocs != NULL ? r->reloc_cnt : 0u,
                    .taint_flags = r->taint_flags,
                    .mops = r->mops,
                    .sig_lo = r->h_sig_lo,
                    .sig_hi = r->h_sig_hi,
                    .merkle_whole_lo = r->h_whole_lo,
                    .merkle_whole_hi = r->h_whole_hi,
                    .merkle_field_lo = r->h_field_lo,
                    .merkle_field_hi = r->h_field_hi,
                };
                fwrite(&h, sizeof(h), 1u, pf);
                if (h.norm_tok_bytes > 0u) { fwrite(r->norm_tok_buf, 1u, h.norm_tok_bytes, pf); }
                if (h.dep_cnt > 0u) { fwrite(r->deps, sizeof(WfMkDep), h.dep_cnt, pf); }
                if (h.text_bytes > 0u) { fwrite(r->text_buf, 1u, h.text_bytes, pf); }
                if (h.rodata_bytes > 0u) { fwrite(r->rodata_buf, 1u, h.rodata_bytes, pf); }
                if (h.reloc_cnt > 0u) { fwrite(r->relocs, sizeof(WfMkReloc), h.reloc_cnt, pf); }
            }
            fclose(pf);
        }
    }
}

#endif // BUSTER_WF_MERKLE_CENSUS
#endif // WF_MC_IMPL
#endif // BUSTER_WF_MERKLE_TIME || BUSTER_WF_MERKLE_CENSUS
