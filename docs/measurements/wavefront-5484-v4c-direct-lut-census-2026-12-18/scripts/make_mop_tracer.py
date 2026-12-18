#!/usr/bin/env python3
"""Create a disposable, 100%-.o-identical mop-census & trace-capture build tree in $ROOT/tracer_src."""
import os, shutil, sys

src_root = sys.argv[1]
dst_root = sys.argv[2]

if os.path.exists(dst_root):
    shutil.rmtree(dst_root)
shutil.copytree(src_root, dst_root)

def patch_file(rel, old, new):
    path = os.path.join(dst_root, rel)
    txt = open(path).read()
    assert old in txt, f"Anchor not found in {rel}:\n{old[:200]}"
    assert txt.count(old) == 1, f"Anchor matched {txt.count(old)} times in {rel}:\n{old[:200]}"
    open(path, "w").write(txt.replace(old, new, 1))

# 1. Add V4-C tracer header/state & hooks in c_wavefront_encode.c right after wf_enc_flags[64].
tracer_code = r'''
// ==================== V4-C PASSIVE MOP CENSUS & EXACT TRACE CAPTURE ====================
#include <stdio.h>
#include <stdlib.h>

enum WfV4cEvKind
{
    WF_V4C_EV_MOP = 0,
    WF_V4C_EV_PROLOG_BEGIN = 1,
    WF_V4C_EV_PROLOG_TRIM = 2,
    WF_V4C_EV_OVERWRITE_LAST = 3,
    WF_V4C_EV_RETARGET_JCC = 4,
    WF_V4C_EV_FLUSHED_SUB_PATCH = 5,
    WF_V4C_EV_RAW_RELOC = 6,
    WF_V4C_EV_TILE_PATCH = 7,
    WF_V4C_EV_MID_FLUSH = 8,
};

typedef struct WfV4cTraceRec WfV4cTraceRec;
struct WfV4cTraceRec
{
    uint64_t a;
    uint64_t b;
};

typedef struct WfV4cPrologLog WfV4cPrologLog;
struct WfV4cPrologLog
{
    uint32_t seq;
    uint32_t start_mc;
    uint32_t sub_rsp_idx;
    uint32_t used_callee;
    int32_t initial_stack;
    uint32_t fn_start_lbl;
};

typedef struct WfV4cTrimLog WfV4cTrimLog;
struct WfV4cTrimLog
{
    uint32_t seq;
    uint32_t start_mc;
    uint32_t sub_rsp_idx;
    uint32_t end_mc;
    uint32_t used_callee;
    uint32_t assigned;
    int32_t initial_stack;
    int32_t patched_sub;
    uint32_t fn_start_lbl;
};

typedef struct WfV4cOverwriteLog WfV4cOverwriteLog;
struct WfV4cOverwriteLog
{
    uint32_t seq;
    uint32_t mc_idx;
    uint64_t orig_mop;
};

typedef struct WfV4cRetargetLog WfV4cRetargetLog;
struct WfV4cRetargetLog
{
    uint32_t seq;
    uint32_t start_mc;
    uint32_t end_mc;
    uint32_t old_lbl;
    uint32_t new_lbl;
};

typedef struct WfV4cFlushedSubLog WfV4cFlushedSubLog;
struct WfV4cFlushedSubLog
{
    uint32_t seq;
    uint32_t at_mc;
    uint32_t fn_start_lbl;
    uint32_t used_callee;
    int32_t needed;
};

typedef struct WfV4cCensus WfV4cCensus;
struct WfV4cCensus
{
    bool init_done;
    const char* census_path;
    const char* trace_prefix;
    FILE* trace_fp;

    uint64_t units;
    uint64_t flush_calls;
    uint64_t tile_patch_calls;
    uint64_t chunks16;
    uint64_t sib_chunks16;
    uint64_t sib_lanes;
    uint64_t rare_chunks16;
    uint64_t rare_div_chunks16;

    uint64_t total_mops;
    uint64_t op_count[64];
    uint64_t raw_mops;
    uint64_t len_hist[16];
    uint64_t raw_call_len_hist[32];
    uint64_t raw_call_gt15;
    uint64_t raw_reloc_calls;

    uint64_t disp0_cnt;
    uint64_t disp8_cnt;
    uint64_t disp8_rbp0_cnt;
    uint64_t disp32_cnt;
    uint64_t imm8_alu_cnt;
    uint64_t imm32_alu_cnt;
    uint64_t mov0_xor_cnt;
    uint64_t mov_nonzero_cnt;
    uint64_t drop_rex_cnt;

    uint64_t pure_le8_fast;
    uint64_t pure_le8_rare;
    uint64_t sib_le8;
    uint64_t sib_9b;
    uint64_t label_mops;
    uint64_t branch_mops;
    uint64_t reloc_mops;
    uint64_t nop_mops;

    uint64_t total_fns;
    uint64_t unflushed_fns;
    uint64_t flushed_fns;
    uint64_t trimmed_fns;
    uint64_t dropped_pushes;
    uint64_t flushed_sub_patches;
    uint64_t setcc_to_jcc_overwrites;
    uint64_t sc_meta_retargets;
    uint64_t sc_meta_jccs_rewritten;
    uint64_t total_branch_patches;
    uint64_t total_fn_fixups;
    uint64_t total_label_data_fixups;
    uint64_t total_relocs_prefold;
    uint64_t total_text_bytes;

    // Per-flush chronological mutation logs (reset on each wf_encode_flush)
    uint32_t seq;
    uint32_t prolog_cnt;
    WfV4cPrologLog prologs[8192];
    uint32_t trim_cnt;
    WfV4cTrimLog trims[8192];
    uint32_t ovw_cnt;
    WfV4cOverwriteLog ovws[8192];
    uint32_t retgt_cnt;
    WfV4cRetargetLog retgts[8192];
    uint32_t orig_lbl_set[BUSTER_WF_MOP_RING_CAP];
    uint32_t orig_lbl_val[BUSTER_WF_MOP_RING_CAP];
    uint32_t orig_lbl_gen;
    uint32_t fsub_cnt;
    WfV4cFlushedSubLog fsubs[1024];
    uint32_t flush_reason; // 0=mid, 1=prolog6144, 2=tile_patch, 3=raw_reloc
    uint64_t trace_events;
    uint64_t log_overflows;
};

static WfV4cCensus g_v4c;

static void wf_v4c_write_census_atexit(void)
{
    if (g_v4c.trace_fp != NULL)
    {
        fclose(g_v4c.trace_fp);
        g_v4c.trace_fp = NULL;
    }
    if (g_v4c.census_path == NULL)
    {
        return;
    }
    FILE* fp = fopen(g_v4c.census_path, "w");
    if (fp == NULL)
    {
        return;
    }
    fprintf(fp, "{\n");
    fprintf(fp, "  \"units\": %llu,\n", (unsigned long long)g_v4c.units);
    fprintf(fp, "  \"flush_calls\": %llu,\n", (unsigned long long)g_v4c.flush_calls);
    fprintf(fp, "  \"tile_patch_calls\": %llu,\n", (unsigned long long)g_v4c.tile_patch_calls);
    fprintf(fp, "  \"chunks16\": %llu,\n", (unsigned long long)g_v4c.chunks16);
    fprintf(fp, "  \"sib_chunks16\": %llu,\n", (unsigned long long)g_v4c.sib_chunks16);
    fprintf(fp, "  \"sib_lanes\": %llu,\n", (unsigned long long)g_v4c.sib_lanes);
    fprintf(fp, "  \"rare_chunks16\": %llu,\n", (unsigned long long)g_v4c.rare_chunks16);
    fprintf(fp, "  \"rare_div_chunks16\": %llu,\n", (unsigned long long)g_v4c.rare_div_chunks16);
    fprintf(fp, "  \"total_mops\": %llu,\n", (unsigned long long)g_v4c.total_mops);
    fprintf(fp, "  \"raw_mops\": %llu,\n", (unsigned long long)g_v4c.raw_mops);
    fprintf(fp, "  \"raw_reloc_calls\": %llu,\n", (unsigned long long)g_v4c.raw_reloc_calls);
    fprintf(fp, "  \"disp0_cnt\": %llu,\n", (unsigned long long)g_v4c.disp0_cnt);
    fprintf(fp, "  \"disp8_cnt\": %llu,\n", (unsigned long long)g_v4c.disp8_cnt);
    fprintf(fp, "  \"disp8_rbp0_cnt\": %llu,\n", (unsigned long long)g_v4c.disp8_rbp0_cnt);
    fprintf(fp, "  \"disp32_cnt\": %llu,\n", (unsigned long long)g_v4c.disp32_cnt);
    fprintf(fp, "  \"imm8_alu_cnt\": %llu,\n", (unsigned long long)g_v4c.imm8_alu_cnt);
    fprintf(fp, "  \"imm32_alu_cnt\": %llu,\n", (unsigned long long)g_v4c.imm32_alu_cnt);
    fprintf(fp, "  \"mov0_xor_cnt\": %llu,\n", (unsigned long long)g_v4c.mov0_xor_cnt);
    fprintf(fp, "  \"mov_nonzero_cnt\": %llu,\n", (unsigned long long)g_v4c.mov_nonzero_cnt);
    fprintf(fp, "  \"drop_rex_cnt\": %llu,\n", (unsigned long long)g_v4c.drop_rex_cnt);
    fprintf(fp, "  \"pure_le8_fast\": %llu,\n", (unsigned long long)g_v4c.pure_le8_fast);
    fprintf(fp, "  \"pure_le8_rare\": %llu,\n", (unsigned long long)g_v4c.pure_le8_rare);
    fprintf(fp, "  \"sib_le8\": %llu,\n", (unsigned long long)g_v4c.sib_le8);
    fprintf(fp, "  \"sib_9b\": %llu,\n", (unsigned long long)g_v4c.sib_9b);
    fprintf(fp, "  \"label_mops\": %llu,\n", (unsigned long long)g_v4c.label_mops);
    fprintf(fp, "  \"branch_mops\": %llu,\n", (unsigned long long)g_v4c.branch_mops);
    fprintf(fp, "  \"reloc_mops\": %llu,\n", (unsigned long long)g_v4c.reloc_mops);
    fprintf(fp, "  \"nop_mops\": %llu,\n", (unsigned long long)g_v4c.nop_mops);
    fprintf(fp, "  \"total_fns\": %llu,\n", (unsigned long long)g_v4c.total_fns);
    fprintf(fp, "  \"unflushed_fns\": %llu,\n", (unsigned long long)g_v4c.unflushed_fns);
    fprintf(fp, "  \"flushed_fns\": %llu,\n", (unsigned long long)g_v4c.flushed_fns);
    fprintf(fp, "  \"trimmed_fns\": %llu,\n", (unsigned long long)g_v4c.trimmed_fns);
    fprintf(fp, "  \"dropped_pushes\": %llu,\n", (unsigned long long)g_v4c.dropped_pushes);
    fprintf(fp, "  \"flushed_sub_patches\": %llu,\n", (unsigned long long)g_v4c.flushed_sub_patches);
    fprintf(fp, "  \"setcc_to_jcc_overwrites\": %llu,\n", (unsigned long long)g_v4c.setcc_to_jcc_overwrites);
    fprintf(fp, "  \"sc_meta_retargets\": %llu,\n", (unsigned long long)g_v4c.sc_meta_retargets);
    fprintf(fp, "  \"sc_meta_jccs_rewritten\": %llu,\n", (unsigned long long)g_v4c.sc_meta_jccs_rewritten);
    fprintf(fp, "  \"total_branch_patches\": %llu,\n", (unsigned long long)g_v4c.total_branch_patches);
    fprintf(fp, "  \"total_fn_fixups\": %llu,\n", (unsigned long long)g_v4c.total_fn_fixups);
    fprintf(fp, "  \"total_label_data_fixups\": %llu,\n", (unsigned long long)g_v4c.total_label_data_fixups);
    fprintf(fp, "  \"total_relocs_prefold\": %llu,\n", (unsigned long long)g_v4c.total_relocs_prefold);
    fprintf(fp, "  \"total_text_bytes\": %llu,\n", (unsigned long long)g_v4c.total_text_bytes);
    fprintf(fp, "  \"trace_events\": %llu,\n", (unsigned long long)g_v4c.trace_events);
    fprintf(fp, "  \"log_overflows\": %llu,\n", (unsigned long long)g_v4c.log_overflows);
    fprintf(fp, "  \"op_count\": [");
    for (int i = 0; i < 64; i++) fprintf(fp, "%s%llu", i ? "," : "", (unsigned long long)g_v4c.op_count[i]);
    fprintf(fp, "],\n  \"len_hist\": [");
    for (int i = 0; i < 16; i++) fprintf(fp, "%s%llu", i ? "," : "", (unsigned long long)g_v4c.len_hist[i]);
    fprintf(fp, "],\n  \"raw_call_len_hist\": [");
    for (int i = 0; i < 32; i++) fprintf(fp, "%s%llu", i ? "," : "", (unsigned long long)g_v4c.raw_call_len_hist[i]);
    fprintf(fp, "],\n  \"raw_call_gt15\": %llu\n}\n", (unsigned long long)g_v4c.raw_call_gt15);
    fclose(fp);
}

static void wf_v4c_init(void)
{
    if (!g_v4c.init_done)
    {
        g_v4c.init_done = true;
        g_v4c.orig_lbl_gen = 1u;
        g_v4c.census_path = getenv("WF_V4C_CENSUS_OUT");
        g_v4c.trace_prefix = getenv("WF_V4C_TRACE_OUT");
        if (g_v4c.trace_prefix != NULL && g_v4c.trace_prefix[0] != '\0')
        {
            char p[1024];
            snprintf(p, sizeof(p), "%s.wfmtrace", g_v4c.trace_prefix);
            g_v4c.trace_fp = fopen(p, "wb");
        }
        atexit(wf_v4c_write_census_atexit);
    }
}

static inline void wf_v4c_emit_rec(uint64_t a, uint64_t b)
{
    if (g_v4c.trace_fp != NULL)
    {
        WfV4cTraceRec r = { a, b };
        fwrite(&r, sizeof(r), 1, g_v4c.trace_fp);
        g_v4c.trace_events += 1u;
    }
}

static inline void wf_v4c_note_raw_call(uint32_t n)
{
    wf_v4c_init();
    if (n < 32u) g_v4c.raw_call_len_hist[n] += 1u;
    if (n > 15u) g_v4c.raw_call_gt15 += 1u;
}

static void wf_v4c_before_flush(WfEngine* eng, uint32_t total)
{
    wf_v4c_init();
    g_v4c.flush_calls += 1u;
    g_v4c.total_mops += total;
    const uint32_t padded = (total + 15u) & ~15u;
    g_v4c.chunks16 += padded / 16u;

    // 1. Exact #5239 mop census over eng->mops[0..total)
    for (uint32_t b = 0u; b < padded; b += 16u)
    {
        bool chunk_sib = false;
        bool chunk_rare = false;
        bool chunk_div = false;
        const uint32_t lim = (b + 16u <= total) ? 16u : (total - b);
        for (uint32_t lane = 0u; lane < lim; lane += 1u)
        {
            const uint64_t mop = eng->mops[b + lane];
            const uint32_t lo = (uint32_t)mop;
            const int32_t imm_raw = (int32_t)(uint32_t)(mop >> 32);
            const uint32_t op = lo & 0x3fu;
            const uint32_t sz = (lo >> 6) & 3u;
            const uint32_t dst = (lo >> 8) & 15u;
            const uint32_t src = (lo >> 12) & 15u;
            const uint32_t aux = (lo >> 16) & 15u;
            const uint32_t fl = (lo >> 20) & 15u;
            const bool is_raw = (fl & BUSTER_WF_MOP_FLAG_RAW) != 0u;
            const uint8_t lwfmt = wf_enc_lwfmt[op];
            const uint8_t flags = wf_enc_flags[op];
            const uint32_t fmt = (lwfmt >> 4) & 7u;
            const bool is_rare = (lwfmt & 0x80u) != 0u;
            if (is_rare) chunk_rare = true;
            if (op == WF_MOP_CDQ_IDIV || op == WF_MOP_XOR_DIV) chunk_div = true;

            if (is_raw)
            {
                g_v4c.raw_mops += 1u;
                const uint32_t rlen = aux & 7u;
                g_v4c.len_hist[rlen < 16u ? rlen : 15u] += 1u;
                continue;
            }
            g_v4c.op_count[op] += 1u;
            uint32_t len = lwfmt & 0x0fu;
            const bool zero_imm = (fl & (BUSTER_WF_MOP_FLAG_RELOC | BUSTER_WF_MOP_FLAG_BRANCH)) != 0u;
            const int32_t imm = zero_imm ? 0 : imm_raw;
            const bool imm8 = ((int32_t)(int8_t)imm == imm);
            const bool imm0 = (imm == 0);

            bool d0 = false, d8 = false, alu8 = false, mov0 = false;
            if ((flags & WF_EF_MEM_DISP) != 0u)
            {
                const bool rm5 = ((src & 7u) == 5u);
                if (imm0 && !rm5)
                {
                    d0 = true;
                    len -= 4u;
                    g_v4c.disp0_cnt += 1u;
                }
                else if (imm8)
                {
                    d8 = true;
                    len -= 3u;
                    g_v4c.disp8_cnt += 1u;
                    if (imm0 && rm5) g_v4c.disp8_rbp0_cnt += 1u;
                }
                else
                {
                    g_v4c.disp32_cnt += 1u;
                }
            }
            if ((flags & WF_EF_IMM8_ALU) != 0u)
            {
                if (imm8) { alu8 = true; len -= 3u; g_v4c.imm8_alu_cnt += 1u; }
                else { g_v4c.imm32_alu_cnt += 1u; }
            }
            if ((flags & WF_EF_MOV_RI) != 0u)
            {
                if (imm0) { mov0 = true; len -= 4u; g_v4c.mov0_xor_cnt += 1u; }
                else { g_v4c.mov_nonzero_cnt += 1u; }
            }
            (void)d0; (void)d8; (void)alu8;

            // Compute byte0 of out_lo to match km_drop_rex exactly
            uint32_t rex_w = 0x40u | ((sz == 3u) ? 8u : 0u);
            uint32_t dhi = dst >> 3;
            uint32_t shi = src >> 3;
            uint32_t byte0 = 0u;
            if (is_rare)
            {
                byte0 = 0u; // NO_DROP_REX set on all rare ops
            }
            else if (fmt == WF_FMT_RR_SD)
            {
                byte0 = rex_w | (shi << 2) | dhi;
            }
            else if (fmt == WF_FMT_IMM32)
            {
                uint32_t rexd = (mov0 ? 0x40u : rex_w) | dhi;
                if (((flags & WF_EF_IMUL_RI) != 0u) || mov0) rexd |= (dhi << 2);
                byte0 = rexd;
            }
            else if (fmt == WF_FMT_MEM_DS || fmt == WF_FMT_0F_DS)
            {
                byte0 = rex_w | (dhi << 2) | shi;
            }
            else if (fmt == WF_FMT_CTRL)
            {
                byte0 = wf_enc_op0[op];
            }
            else if (fmt == WF_FMT_PUSHPOP)
            {
                byte0 = 0x40u | dhi;
            }

            bool keep_rex = (flags & WF_EF_NO_DROP_REX) != 0u ||
                            ((flags & WF_EF_BYTE_DST) != 0u && (dst & 4u) != 0u) ||
                            ((flags & WF_EF_BYTE_SRC) != 0u && (src & 4u) != 0u);
            if (byte0 == 0x40u && !keep_rex)
            {
                len -= 1u;
                g_v4c.drop_rex_cnt += 1u;
            }

            bool is_sib = ((flags & WF_EF_SIB_OP) != 0u) && ((src & 7u) == 4u);
            if (is_sib)
            {
                chunk_sib = true;
                g_v4c.sib_lanes += 1u;
                len += 1u;
            }
            g_v4c.len_hist[len < 16u ? len : 15u] += 1u;

            if ((fl & BUSTER_WF_MOP_FLAG_LABEL) != 0u) g_v4c.label_mops += 1u;
            else if ((fl & BUSTER_WF_MOP_FLAG_BRANCH) != 0u) g_v4c.branch_mops += 1u;
            else if ((fl & BUSTER_WF_MOP_FLAG_RELOC) != 0u) g_v4c.reloc_mops += 1u;
            else if (op == WF_MOP_NOP) g_v4c.nop_mops += 1u;
            else if (is_sib)
            {
                if (len <= 8u) g_v4c.sib_le8 += 1u;
                else g_v4c.sib_9b += 1u;
            }
            else if (is_rare) g_v4c.pure_le8_rare += 1u;
            else g_v4c.pure_le8_fast += 1u;
        }
        if (chunk_sib) g_v4c.sib_chunks16 += 1u;
        if (chunk_rare) g_v4c.rare_chunks16 += 1u;
        if (chunk_div) g_v4c.rare_div_chunks16 += 1u;
    }

    // 2. If tracing, reconstruct exact pre-trim/pre-retarget mops and emit chronological events!
    if (g_v4c.trace_fp != NULL)
    {
        static uint64_t recon[BUSTER_WF_MOP_RING_CAP];
        memcpy(recon, eng->mops, (size_t)total * sizeof(uint64_t));

        // Restore original JCC labels before any sc_meta retargets
        for (uint32_t i = 0u; i < total; i += 1u)
        {
            if (g_v4c.orig_lbl_set[i] == g_v4c.orig_lbl_gen)
            {
                recon[i] = (recon[i] & UINT64_C(0xffffffff)) | ((uint64_t)g_v4c.orig_lbl_val[i] << 32);
            }
        }
        // Restore original pre-#5302 prologue mops (pushes + initial_stack)
        static const uint8_t callee_regs[5] = { WF_REG_RBX, WF_REG_R13, WF_REG_R14, WF_REG_R15, WF_REG_R12 };
        for (uint32_t ti = 0u; ti < g_v4c.trim_cnt; ti += 1u)
        {
            const WfV4cTrimLog* const tr = &g_v4c.trims[ti];
            for (uint32_t k = 0u; k < tr->used_callee; k += 1u)
            {
                const uint32_t idx = tr->sub_rsp_idx - tr->used_callee + k;
                if (idx < total)
                {
                    recon[idx] = wf_mop_pack(WF_MOP_PUSH_R, 3u, callee_regs[k], 0u, 0u, 0u, 0);
                }
            }
            if (tr->sub_rsp_idx < total)
            {
                recon[tr->sub_rsp_idx] = wf_mop_pack(WF_MOP_SUB_RI, 3u, WF_REG_RSP, 0u, 0u, 0u, tr->initial_stack);
            }
        }

        // Emit mops[0..total) interleaved with chronological prolog_begin / overwrite / retarget / trim / flushed_sub
        uint32_t pi = 0u, oi = 0u, ri = 0u, ti = 0u, fi = 0u;
        for (uint32_t i = 0u; i <= total; i += 1u)
        {
            // Events that occurred at boundary `i` (before mop `i` is emitted):
            // Emit any end_mc==i events (retgt, trim, fsub) in seq order BEFORE prolog_begin at start_mc==i
            for (;;)
            {
                uint32_t best_seq = UINT32_MAX;
                int best_kind = 0;
                if (ri < g_v4c.retgt_cnt && g_v4c.retgts[ri].end_mc == i && g_v4c.retgts[ri].seq < best_seq)
                { best_seq = g_v4c.retgts[ri].seq; best_kind = 1; }
                if (ti < g_v4c.trim_cnt && g_v4c.trims[ti].end_mc == i && g_v4c.trims[ti].seq < best_seq)
                { best_seq = g_v4c.trims[ti].seq; best_kind = 2; }
                if (fi < g_v4c.fsub_cnt && g_v4c.fsubs[fi].at_mc == i && g_v4c.fsubs[fi].seq < best_seq)
                { best_seq = g_v4c.fsubs[fi].seq; best_kind = 3; }
                if (pi < g_v4c.prolog_cnt && g_v4c.prologs[pi].start_mc == i && g_v4c.prologs[pi].seq < best_seq)
                { best_seq = g_v4c.prologs[pi].seq; best_kind = 4; }
                if (best_kind == 0) break;
                if (best_kind == 1)
                {
                    const WfV4cRetargetLog* r = &g_v4c.retgts[ri++];
                    uint64_t a = ((uint64_t)WF_V4C_EV_RETARGET_JCC << 24) | ((uint64_t)(r->end_mc - r->start_mc) << 32);
                    uint64_t b = (uint64_t)r->old_lbl | ((uint64_t)r->new_lbl << 32);
                    wf_v4c_emit_rec(a, b);
                }
                else if (best_kind == 2)
                {
                    const WfV4cTrimLog* t = &g_v4c.trims[ti++];
                    uint64_t a = ((uint64_t)WF_V4C_EV_PROLOG_TRIM << 24) |
                                 ((uint64_t)t->used_callee) | ((uint64_t)t->assigned << 8) |
                                 ((uint64_t)(uint32_t)t->patched_sub << 32);
                    uint64_t b = (uint64_t)(t->end_mc - t->start_mc) | ((uint64_t)t->fn_start_lbl << 32);
                    wf_v4c_emit_rec(a, b);
                }
                else if (best_kind == 3)
                {
                    const WfV4cFlushedSubLog* f = &g_v4c.fsubs[fi++];
                    uint64_t a = ((uint64_t)WF_V4C_EV_FLUSHED_SUB_PATCH << 24) |
                                 ((uint64_t)f->used_callee) | ((uint64_t)(uint32_t)f->needed << 32);
                    uint64_t b = (uint64_t)f->fn_start_lbl;
                    wf_v4c_emit_rec(a, b);
                }
                else if (best_kind == 4)
                {
                    const WfV4cPrologLog* p = &g_v4c.prologs[pi++];
                    uint64_t a = ((uint64_t)WF_V4C_EV_PROLOG_BEGIN << 24) |
                                 ((uint64_t)p->used_callee) | ((uint64_t)(uint32_t)p->initial_stack << 32);
                    uint64_t b = (uint64_t)p->fn_start_lbl;
                    wf_v4c_emit_rec(a, b);
                }
            }
            if (i < total)
            {
                // Check if mop `i` was overwritten via SETCC->JCC
                while (oi < g_v4c.ovw_cnt && g_v4c.ovws[oi].mc_idx < i) oi++;
                if (oi < g_v4c.ovw_cnt && g_v4c.ovws[oi].mc_idx == i)
                {
                    // Emit original mop(s), then EV_OVERWRITE_LAST with final mop!
                    wf_v4c_emit_rec(g_v4c.ovws[oi].orig_mop, 0u);
                    oi++;
                    while (oi < g_v4c.ovw_cnt && g_v4c.ovws[oi].mc_idx == i)
                    {
                        wf_v4c_emit_rec(((uint64_t)WF_V4C_EV_OVERWRITE_LAST << 24) | g_v4c.ovws[oi].orig_mop, 0u);
                        oi++;
                    }
                    wf_v4c_emit_rec(((uint64_t)WF_V4C_EV_OVERWRITE_LAST << 24) | recon[i], 0u);
                }
                else
                {
                    wf_v4c_emit_rec(recon[i], 0u);
                }
            }
        }
        // If this flush was NOT triggered by tile_patch or raw_reloc or prolog6144, note exact flush boundary if needed
        if (g_v4c.flush_reason == 0u)
        {
            wf_v4c_emit_rec(((uint64_t)WF_V4C_EV_MID_FLUSH << 24), (uint64_t)total);
        }
    }

    // Reset per-flush logs
    g_v4c.prolog_cnt = 0u;
    g_v4c.trim_cnt = 0u;
    g_v4c.ovw_cnt = 0u;
    g_v4c.retgt_cnt = 0u;
    g_v4c.fsub_cnt = 0u;
    g_v4c.orig_lbl_gen += 1u;
    g_v4c.flush_reason = 0u;
}
'''

patch_file(
    "src/buster/compiler/c_wavefront_encode.c",
    "    [WF_MOP_IMUL_RI] = WF_EF_IMM8_ALU | WF_EF_IMUL_RI,\n};",
    "    [WF_MOP_IMUL_RI] = WF_EF_IMM8_ALU | WF_EF_IMUL_RI,\n};\n" + tracer_code,
)

# 2. Hook wf_encode_flush entry
patch_file(
    "src/buster/compiler/c_wavefront_encode.c",
    "    if (total != 0u)\n    {\n        const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);",
    "    if (total != 0u)\n    {\n        wf_v4c_before_flush(eng, total);\n        const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);",
)

# 3. Hook wf_emit_raw_u32 / u64 / cold / raw_reloc_cold
patch_file(
    "src/buster/compiler/c_wavefront_encode.c",
    "static inline __attribute__((always_inline)) void wf_emit_raw_u32(WfEngine* eng, uint32_t w, uint32_t n)\n{\n    const uint32_t mc = eng->mop_count;",
    "static inline __attribute__((always_inline)) void wf_emit_raw_u32(WfEngine* eng, uint32_t w, uint32_t n)\n{\n    wf_v4c_note_raw_call(n);\n    const uint32_t mc = eng->mop_count;",
)
patch_file(
    "src/buster/compiler/c_wavefront_encode.c",
    "static inline __attribute__((always_inline)) void wf_emit_raw_u64(WfEngine* eng, uint64_t w, uint32_t n)\n{\n    const uint32_t mc = eng->mop_count;",
    "static inline __attribute__((always_inline)) void wf_emit_raw_u64(WfEngine* eng, uint64_t w, uint32_t n)\n{\n    wf_v4c_note_raw_call(n);\n    const uint32_t mc = eng->mop_count;",
)
patch_file(
    "src/buster/compiler/c_wavefront_encode.c",
    "static void wf_emit_raw_cold(WfEngine* eng, const uint8_t* bytes, uint32_t n)\n{\n    if (n != 0u)",
    "static void wf_emit_raw_cold(WfEngine* eng, const uint8_t* bytes, uint32_t n)\n{\n    if (n != 0u) { wf_v4c_note_raw_call(n); }\n    if (n != 0u)",
)
patch_file(
    "src/buster/compiler/c_wavefront_encode.c",
    "static void wf_emit_raw_reloc_cold(WfEngine* eng, const uint8_t* bytes, uint32_t n, uint32_t disp_off, uint32_t sym_idx, int32_t addend, uint32_t rtype)\n{\n    wf_encode_flush(eng);",
    """static void wf_emit_raw_reloc_cold(WfEngine* eng, const uint8_t* bytes, uint32_t n, uint32_t disp_off, uint32_t sym_idx, int32_t addend, uint32_t rtype)
{
    wf_v4c_init();
    g_v4c.flush_reason = 3u;
    wf_encode_flush(eng);
    g_v4c.raw_reloc_calls += 1u;
    if (g_v4c.trace_fp != NULL)
    {
        uint64_t b0 = 0u, b1 = 0u;
        uint8_t tmpb[16] = {0};
        if (n <= 16u) memcpy(tmpb, bytes, n);
        memcpy(&b0, tmpb, 8u);
        memcpy(&b1, tmpb + 8u, 8u);
        uint64_t a = ((uint64_t)WF_V4C_EV_RAW_RELOC << 24) | ((uint64_t)(n & 0xffu)) | ((uint64_t)(disp_off & 0xffu) << 8) | ((uint64_t)(rtype & 0xffu) << 16) | ((uint64_t)sym_idx << 32);
        wf_v4c_emit_rec(a, (uint64_t)(uint32_t)addend);
        wf_v4c_emit_rec(b0, b1);
    }""",
)

# 4. Hook wf_flush_and_patch_tile
patch_file(
    "src/buster/compiler/c_wavefront_encode.c",
    "static void wf_flush_and_patch_tile(WfEngine* eng)\n{\n    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n    wf_encode_flush(eng);",
    """static void wf_flush_and_patch_tile(WfEngine* eng)
{
    wf_v4c_init();
    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);
    g_v4c.flush_reason = 2u;
    wf_encode_flush(eng);
    g_v4c.tile_patch_calls += 1u;
    g_v4c.total_branch_patches += eng->patch_count;
    g_v4c.total_fn_fixups += eng->fn_fixup_count;
    g_v4c.total_label_data_fixups += eng->label_data_fixup_count;
    if (g_v4c.trace_fp != NULL)
    {
        wf_v4c_emit_rec(((uint64_t)WF_V4C_EV_TILE_PATCH << 24) | ((uint64_t)eng->fn_fixup_count << 32), (uint64_t)eng->patch_count);
    }""",
)

# 5. Hook wf_build_elf right before wf_fold_local_text_relocs to capture golden pre-fold .text and relocs!
patch_file(
    "src/buster/compiler/c_wavefront_encode.c",
    "        if (eng->reloc_count != 0u && eng->local_sym_count != 0u && eng->sym_count > 1u && eng->text_used >= 4u)\n        {\n            wf_fold_local_text_relocs(eng);\n        }",
    """        wf_v4c_init();
        g_v4c.units += 1u;
        g_v4c.total_relocs_prefold += eng->reloc_count;
        g_v4c.total_text_bytes += eng->text_used;
        if (g_v4c.trace_prefix != NULL && g_v4c.trace_prefix[0] != '\\0')
        {
            char p[1024];
            snprintf(p, sizeof(p), "%s.gold.text", g_v4c.trace_prefix);
            FILE* f1 = fopen(p, "wb");
            if (f1 != NULL) { fwrite(eng->text, 1, eng->text_used, f1); fclose(f1); }
            snprintf(p, sizeof(p), "%s.gold.relocs", g_v4c.trace_prefix);
            FILE* f2 = fopen(p, "wb");
            if (f2 != NULL) { fwrite(eng->relocs, sizeof(WfObjReloc), eng->reloc_count, f2); fclose(f2); }
        }
        if (eng->reloc_count != 0u && eng->local_sym_count != 0u && eng->sym_count > 1u && eng->text_used >= 4u)
        {
            wf_fold_local_text_relocs(eng);
        }""",
)

# 6. Hook retroactive sites and #5302 prologue trim in c_wavefront_lower.c
# 6a. L9382 wf_emit_sc_branch_warm overwrite
patch_file(
    "src/buster/compiler/c_wavefront_lower.c",
    "        const uint32_t jcc = jump_true ? vtop_cc : (vtop_cc ^ 1u);\n        eng->mops[eng->mop_count - 1u] = wf_mop_pack(WF_MOP_JCC_REL32, 2u, 0u, 0u, jcc, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)lbl);",
    """        const uint32_t jcc = jump_true ? vtop_cc : (vtop_cc ^ 1u);
        g_v4c.setcc_to_jcc_overwrites += 1u;
        if (g_v4c.ovw_cnt < 8192u)
        {
            g_v4c.ovws[g_v4c.ovw_cnt++] = (WfV4cOverwriteLog){ ++g_v4c.seq, eng->mop_count - 1u, eng->mops[eng->mop_count - 1u] };
        }
        else { g_v4c.log_overflows += 1u; }
        eng->mops[eng->mop_count - 1u] = wf_mop_pack(WF_MOP_JCC_REL32, 2u, 0u, 0u, jcc, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)lbl);""",
)

# 6b. L9555 sc_meta retarget loop
patch_file(
    "src/buster/compiler/c_wavefront_lower.c",
    """            if (sc == 1u)
            {
                const uint32_t mc = eng->mop_count;
                for (uint32_t k = (uint32_t)(saved >> 32) & 0xffffu; k < mc; k += 1u)
                {
                    if ((eng->mops[k] & 0x3fu) == WF_MOP_JCC_REL32 && (uint32_t)(eng->mops[k] >> 32) == lbl_sc)
                    {
                        eng->mops[k] = (eng->mops[k] & UINT64_C(0xffffffff)) | ((uint64_t)flbl << 32);
                    }
                }
            }""",
    """            if (sc == 1u)
            {
                const uint32_t mc = eng->mop_count;
                const uint32_t kstart = (uint32_t)(saved >> 32) & 0xffffu;
                g_v4c.sc_meta_retargets += 1u;
                if (g_v4c.retgt_cnt < 8192u)
                {
                    g_v4c.retgts[g_v4c.retgt_cnt++] = (WfV4cRetargetLog){ ++g_v4c.seq, kstart, mc, lbl_sc, flbl };
                }
                else { g_v4c.log_overflows += 1u; }
                for (uint32_t k = kstart; k < mc; k += 1u)
                {
                    if ((eng->mops[k] & 0x3fu) == WF_MOP_JCC_REL32 && (uint32_t)(eng->mops[k] >> 32) == lbl_sc)
                    {
                        g_v4c.sc_meta_jccs_rewritten += 1u;
                        if (g_v4c.orig_lbl_set[k] != g_v4c.orig_lbl_gen)
                        {
                            g_v4c.orig_lbl_set[k] = g_v4c.orig_lbl_gen;
                            g_v4c.orig_lbl_val[k] = lbl_sc;
                        }
                        eng->mops[k] = (eng->mops[k] & UINT64_C(0xffffffff)) | ((uint64_t)flbl << 32);
                    }
                }
            }""",
)

# 6c. L10310 wf_emit_cond overwrite
patch_file(
    "src/buster/compiler/c_wavefront_lower.c",
    """        if (BUSTER_LIKELY(r.cc != 1u))
        {
            eng->mops[eng->mop_count - 1u] = wf_mop_pack(
                WF_MOP_JCC_REL32, 2u, 0u, 0u, (uint32_t)(r.cc ^ 1u), BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)false_label);
        }""",
    """        if (BUSTER_LIKELY(r.cc != 1u))
        {
            g_v4c.setcc_to_jcc_overwrites += 1u;
            if (g_v4c.ovw_cnt < 8192u)
            {
                g_v4c.ovws[g_v4c.ovw_cnt++] = (WfV4cOverwriteLog){ ++g_v4c.seq, eng->mop_count - 1u, eng->mops[eng->mop_count - 1u] };
            }
            else { g_v4c.log_overflows += 1u; }
            eng->mops[eng->mop_count - 1u] = wf_mop_pack(
                WF_MOP_JCC_REL32, 2u, 0u, 0u, (uint32_t)(r.cc ^ 1u), BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)false_label);
        }""",
)

# 6d. L18722 prolog 6144 flush reason
patch_file(
    "src/buster/compiler/c_wavefront_lower.c",
    "    else if (BUSTER_UNLIKELY(eng->mop_count >= BUSTER_WF_MOP_FLUSH_AT))\n    {\n        wf_flush_mops_cold(eng);\n    }",
    "    else if (BUSTER_UNLIKELY(eng->mop_count >= BUSTER_WF_MOP_FLUSH_AT))\n    {\n        g_v4c.flush_reason = 1u;\n        wf_flush_mops_cold(eng);\n    }",
)

# 6e. L18785 prolog begin log
patch_file(
    "src/buster/compiler/c_wavefront_lower.c",
    "    eng->mops[sub_rsp_idx] |= ((uint64_t)(uint32_t)initial_stack << 32);\n    mc += 4u + used_callee;",
    """    eng->mops[sub_rsp_idx] |= ((uint64_t)(uint32_t)initial_stack << 32);
    g_v4c.total_fns += 1u;
    if (g_v4c.prolog_cnt < 8192u)
    {
        g_v4c.prologs[g_v4c.prolog_cnt++] = (WfV4cPrologLog){ ++g_v4c.seq, mc, sub_rsp_idx, used_callee, initial_stack, fn_start_lbl };
    }
    else { g_v4c.log_overflows += 1u; }
    mc += 4u + used_callee;""",
)

# 6f. L18888-18904 #5302 prolog trim & flushed sub patch log
patch_file(
    "src/buster/compiler/c_wavefront_lower.c",
    """        const __mmask8 drop_mask = (__mmask8)((1u << ep_used_callee) - (1u << assigned));
        eng->mops[sub_rsp_idx] = wf_prolog_mops[0][3] | ((uint64_t)(uint32_t)patched_sub << 32);
        _mm512_mask_storeu_epi64((void*)(eng->mops + (sub_rsp_idx - ep_used_callee)), drop_mask, _mm512_setzero_si512());
        ep_callee = assigned;
    }
    else
    {
        const int32_t needed = total_below_rbp - (int32_t)(ep_used_callee * 8u);
        if (needed > initial_stack)
        {
            const uint32_t patch_off = eng->label_off[fn_start_lbl] + 8u + 2u * ep_used_callee;
            if (patch_off + 4u <= eng->text_used)
            {
                const uint32_t n32 = (uint32_t)needed;
                memcpy(eng->text + patch_off, &n32, 4u);
            }
        }
    }""",
    """        const __mmask8 drop_mask = (__mmask8)((1u << ep_used_callee) - (1u << assigned));
        g_v4c.unflushed_fns += 1u;
        if (assigned < ep_used_callee)
        {
            g_v4c.trimmed_fns += 1u;
            g_v4c.dropped_pushes += (ep_used_callee - assigned);
        }
        if (g_v4c.trim_cnt < 8192u)
        {
            g_v4c.trims[g_v4c.trim_cnt++] = (WfV4cTrimLog){
                ++g_v4c.seq, sub_rsp_idx - 3u - ep_used_callee, sub_rsp_idx, eng->mop_count,
                ep_used_callee, assigned, initial_stack, patched_sub, fn_start_lbl
            };
        }
        else { g_v4c.log_overflows += 1u; }
        eng->mops[sub_rsp_idx] = wf_prolog_mops[0][3] | ((uint64_t)(uint32_t)patched_sub << 32);
        _mm512_mask_storeu_epi64((void*)(eng->mops + (sub_rsp_idx - ep_used_callee)), drop_mask, _mm512_setzero_si512());
        ep_callee = assigned;
    }
    else
    {
        g_v4c.flushed_fns += 1u;
        const int32_t needed = total_below_rbp - (int32_t)(ep_used_callee * 8u);
        if (needed > initial_stack)
        {
            g_v4c.flushed_sub_patches += 1u;
            if (g_v4c.fsub_cnt < 1024u)
            {
                g_v4c.fsubs[g_v4c.fsub_cnt++] = (WfV4cFlushedSubLog){ ++g_v4c.seq, eng->mop_count, fn_start_lbl, ep_used_callee, needed };
            }
            else { g_v4c.log_overflows += 1u; }
            const uint32_t patch_off = eng->label_off[fn_start_lbl] + 8u + 2u * ep_used_callee;
            if (patch_off + 4u <= eng->text_used)
            {
                const uint32_t n32 = (uint32_t)needed;
                memcpy(eng->text + patch_off, &n32, 4u);
            }
        }
    }""",
)

# 7. Flush census JSON & trace_fp right before _exit(0) in tools/wavefront/wf_driver.c
patch_file(
    "tools/wavefront/wf_driver.c",
    "                                                                        fflush(stdout);\n                                                                        _exit(0);",
    "                                                                        wf_v4c_write_census_atexit();\n                                                                        fflush(stdout);\n                                                                        _exit(0);",
)

print("Patched tracer_src cleanly:", dst_root)
