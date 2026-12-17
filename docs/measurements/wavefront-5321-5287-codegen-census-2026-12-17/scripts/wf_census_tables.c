// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Generates all Markdown summary tables directly from raw *_5321.tsv, *_5287_hist.tsv,
// *_summary.txt, and *_top_funcs.tsv files (zero hand-computed numbers).
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* const CORPORA[7] = { "sqlite3", "raddbg", "radbin", "lnk", "shell", "lua", "musl" };

typedef struct Row5321
{
    char corpus[32];
    uint64_t units, funcs, total_mops, emitted_mops, text_bytes, text_bytes_5239;
    uint64_t r1_d1_same, r1_d2_same, r1_d3_same, r1_gt3_bb16_same, r1_gt3_dm16_same, r1_gt3_unl_same;
    uint64_t r1_d1_diff, r1_d2_diff, r1_d3_diff, r1_gt3_bb16_diff, r1_chain_bb16;
    uint64_t r2_selfmov64, r2_selfmov32_tot, r2_selfmov32_red;
    uint64_t r3_fwd_win4, r3_fwd_bb, r3_bwd_win4, r3_bwd_bb, r3_lea;
    uint64_t r4_d1, r4_d23, r4_gt3, r4_from_zero;
    uint64_t ov5239_mov0, ov5239_cmp0, ov5239_disp0, ov5239_disp8, ov5239_imm8, ov5239_rel8;
    uint64_t ov5300_end_cap, ov5300_cap_mops, ov5302_dead_mops;
    uint64_t u_win4_gross, u_win4_resid_cap, u_win4_resid_all;
    uint64_t u_bb16_gross, u_bb16_resid_cap, u_bb16_resid_all;
    uint64_t u_bb16_chain_gross, u_bb16_chain_resid_cap, u_bb16_opt_resid_cap;
    uint64_t u_win4_resid_bytes, u_win4_resid_bytes5239, u_bb16_resid_bytes, u_bb16_resid_bytes5239;
    uint64_t loop_mops, loop_win4_resid, loop_bb16_resid, loop_bb16_chain_resid;
} Row5321;

#define NBKT 14
static const char* const BKTS[NBKT] = {
    "1..15", "16", "17..23", "24", "25..31", "32", "33..47", "48",
    "49..63", "64", "65..128", "129..256", "257..511", ">=512"
};

typedef struct HistRow
{
    uint64_t count, mops_today, bytes_today, bytes_today_5239;
    uint64_t avx_insns, avx_mops_8b, avx_bytes, avx_disp32_ops;
    uint64_t sse_mops, sse_bytes_stock, sse_bytes_5239;
} HistRow;

typedef struct CopyExtra
{
    uint64_t scalar_le8, inline12_32, rep_movsb, inline_fast_8_16;
    uint64_t call_stk, call_arg, assign, init_mem, local_st, sret;
    uint64_t ld128_cnt, ld128_mops, ld128_bytes;
    uint64_t alias_extra, l2l_all, l2l_same;
    uint64_t r3_fwd_unp, r3_bwd_unp;
    double bb16_chain_bytes_pct, bb16_chain_bytes5239_pct;
} CopyExtra;

typedef struct HotRow
{
    char label[64];
    uint64_t matched_cycles;
    double stat_loop_bb16_ch;
    double dyn_win4, dyn_bb16_dir, dyn_bb16_ch, dyn_bb16_diff, dyn_5302;
} HotRow;

static double pct(uint64_t a, uint64_t b)
{
    return b ? (100.0 * (double)a / (double)b) : 0.0;
}

static void add_hist(HistRow* dst, const HistRow* src)
{
    dst->count += src->count;
    dst->mops_today += src->mops_today;
    dst->bytes_today += src->bytes_today;
    dst->bytes_today_5239 += src->bytes_today_5239;
    dst->avx_insns += src->avx_insns;
    dst->avx_mops_8b += src->avx_mops_8b;
    dst->avx_bytes += src->avx_bytes;
    dst->avx_disp32_ops += src->avx_disp32_ops;
    dst->sse_mops += src->sse_mops;
    dst->sse_bytes_stock += src->sse_bytes_stock;
    dst->sse_bytes_5239 += src->sse_bytes_5239;
}

static void load_5321(const char* dir, const char* c, Row5321* r)
{
    char p[512];
    snprintf(p, sizeof(p), "%s/%s_5321.tsv", dir, c);
    FILE* f = fopen(p, "r");
    if (!f) { fprintf(stderr, "missing %s\n", p); exit(1); }
    char hdr[4096], line[4096];
    if (!fgets(hdr, sizeof(hdr), f) || !fgets(line, sizeof(line), f)) { fprintf(stderr, "bad %s\n", p); exit(1); }
    fclose(f);
    int n = sscanf(line,
        "%31s\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
        "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64,
        r->corpus, &r->units, &r->funcs, &r->total_mops, &r->emitted_mops, &r->text_bytes, &r->text_bytes_5239,
        &r->r1_d1_same, &r->r1_d2_same, &r->r1_d3_same, &r->r1_gt3_bb16_same, &r->r1_gt3_dm16_same, &r->r1_gt3_unl_same,
        &r->r1_d1_diff, &r->r1_d2_diff, &r->r1_d3_diff, &r->r1_gt3_bb16_diff, &r->r1_chain_bb16,
        &r->r2_selfmov64, &r->r2_selfmov32_tot, &r->r2_selfmov32_red,
        &r->r3_fwd_win4, &r->r3_fwd_bb, &r->r3_bwd_win4, &r->r3_bwd_bb, &r->r3_lea,
        &r->r4_d1, &r->r4_d23, &r->r4_gt3, &r->r4_from_zero,
        &r->ov5239_mov0, &r->ov5239_cmp0, &r->ov5239_disp0, &r->ov5239_disp8, &r->ov5239_imm8, &r->ov5239_rel8,
        &r->ov5300_end_cap, &r->ov5300_cap_mops, &r->ov5302_dead_mops,
        &r->u_win4_gross, &r->u_win4_resid_cap, &r->u_win4_resid_all,
        &r->u_bb16_gross, &r->u_bb16_resid_cap, &r->u_bb16_resid_all,
        &r->u_bb16_chain_gross, &r->u_bb16_chain_resid_cap, &r->u_bb16_opt_resid_cap,
        &r->u_win4_resid_bytes, &r->u_win4_resid_bytes5239, &r->u_bb16_resid_bytes, &r->u_bb16_resid_bytes5239,
        &r->loop_mops, &r->loop_win4_resid, &r->loop_bb16_resid, &r->loop_bb16_chain_resid);
    if (n != 56) { fprintf(stderr, "parse err %s: got %d fields\n", p, n); exit(1); }
}

static void load_5287(const char* dir, const char* c, HistRow copy_h[NBKT], HistRow zero_h[NBKT])
{
    char p[512];
    snprintf(p, sizeof(p), "%s/%s_5287_hist.tsv", dir, c);
    FILE* f = fopen(p, "r");
    if (!f) { fprintf(stderr, "missing %s\n", p); exit(1); }
    char line[1024];
    if (!fgets(line, sizeof(line), f)) exit(1);
    memset(copy_h, 0, NBKT * sizeof(HistRow));
    memset(zero_h, 0, NBKT * sizeof(HistRow));
    while (fgets(line, sizeof(line), f))
    {
        char cc[32], kind[16], bkt[32];
        HistRow h;
        if (sscanf(line, "%31s\t%15s\t%31s\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t"
                         "%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64,
                   cc, kind, bkt, &h.count, &h.mops_today, &h.bytes_today, &h.bytes_today_5239,
                   &h.avx_insns, &h.avx_mops_8b, &h.avx_bytes, &h.avx_disp32_ops,
                   &h.sse_mops, &h.sse_bytes_stock, &h.sse_bytes_5239) == 14)
        {
            for (int b = 0; b < NBKT; b++)
            {
                if (strcmp(bkt, BKTS[b]) == 0)
                {
                    if (strcmp(kind, "copy") == 0) copy_h[b] = h;
                    else zero_h[b] = h;
                }
            }
        }
    }
    fclose(f);
}

static void load_summary_extra(const char* dir, const char* c, CopyExtra* e)
{
    memset(e, 0, sizeof(*e));
    char p[512];
    snprintf(p, sizeof(p), "%s/%s_summary.txt", dir, c);
    FILE* f = fopen(p, "r");
    if (!f) { fprintf(stderr, "missing %s\n", p); exit(1); }
    char line[1024];
    while (fgets(line, sizeof(line), f))
    {
        double dummy = 0.0;
        uint64_t u1 = 0, u2 = 0, u3 = 0, u4 = 0, u5 = 0;
        if (strstr(line, "alias_oracle_extra_hits="))
        {
            sscanf(line, " alias_oracle_extra_hits=%" SCNu64 " (%lf%%m) | bonus_load_to_load_bb16=%" SCNu64 " (same_reg=%" SCNu64 ")",
                   &e->alias_extra, &dummy, &e->l2l_all, &e->l2l_same);
        }
        else if (strstr(line, "Rule 3a fwd_copy_prop:"))
        {
            const char* q = strstr(line, "unproven_liveout=");
            if (q) sscanf(q, "unproven_liveout=%" SCNu64, &e->r3_fwd_unp);
        }
        else if (strstr(line, "Rule 3b bwd_retarget:"))
        {
            const char* q = strstr(line, "unproven_liveout=");
            if (q) sscanf(q, "unproven_liveout=%" SCNu64, &e->r3_bwd_unp);
        }
        else if (strstr(line, "[BB16 + chained]"))
        {
            const char* q = strstr(line, "resid_cap=");
            if (q) sscanf(q, "resid_cap=%" SCNu64 " (%lf%%m, %lf%%B, %lf%%B5239)",
                          &u1, &dummy, &e->bb16_chain_bytes_pct, &e->bb16_chain_bytes5239_pct);
        }
        else if (strstr(line, "[LDOUBLE+I128 16B SEPARATE]:"))
        {
            sscanf(line, " [LDOUBLE+I128 16B SEPARATE]: cnt=%" SCNu64 " mops=%" SCNu64 " B=%" SCNu64,
                   &e->ld128_cnt, &e->ld128_mops, &e->ld128_bytes);
        }
        else if (strstr(line, "[COPY SUBSITES]:"))
        {
            sscanf(line, " [COPY SUBSITES]: va_copy=%" SCNu64 " va_arg=%" SCNu64 " vec_slot=%" SCNu64 " vec_arg=%" SCNu64
                         " call_stk=%" SCNu64 " call_arg=%" SCNu64 " assign=%" SCNu64 " init_mem=%" SCNu64
                         " decl_loop=%" SCNu64 " local_st=%" SCNu64 " sret=%" SCNu64,
                   &u1, &u2, &u3, &u4, &e->call_stk, &e->call_arg, &e->assign, &e->init_mem, &u5, &e->local_st, &e->sret);
        }
        else if (strstr(line, "[COPY PATHS]:"))
        {
            sscanf(line, " [COPY PATHS]: scalar<=8=%" SCNu64 " inline12..32=%" SCNu64 " rep_movsb=%" SCNu64 " inline_fast_8_16=%" SCNu64,
                   &e->scalar_le8, &e->inline12_32, &e->rep_movsb, &e->inline_fast_8_16);
        }
    }
    fclose(f);
}

static bool load_hot_row(const char* dir, const char* tag, const char* label, const char* focus_fn, HotRow* hr)
{
    memset(hr, 0, sizeof(*hr));
    snprintf(hr->label, sizeof(hr->label), "%s", label);
    char p[512];
    snprintf(p, sizeof(p), "%s/%s_summary.txt", dir, tag);
    FILE* f = fopen(p, "r");
    if (!f) return false;
    char line[1024];
    bool got_dyn = false;
    while (fgets(line, sizeof(line), f))
    {
        if (strstr(line, "[Static loops]") && focus_fn == NULL)
        {
            const char* q = strstr(line, "bb16_chain_resid=");
            if (q) sscanf(q, "bb16_chain_resid=%lf%%", &hr->stat_loop_bb16_ch);
        }
        else if (strstr(line, "[Dynamic perf IPs]"))
        {
            if (sscanf(line, " [Dynamic perf IPs] matched_samples=%" SCNu64 " | win4_resid=%lf%% | bb16_direct_resid=%lf%% | bb16_chain_resid=%lf%% | bb16_diff_reload=%lf%% | #5302=%lf%%",
                       &hr->matched_cycles, &hr->dyn_win4, &hr->dyn_bb16_dir, &hr->dyn_bb16_ch, &hr->dyn_bb16_diff, &hr->dyn_5302) == 6)
            {
                got_dyn = true;
            }
        }
    }
    fclose(f);
    if (focus_fn != NULL)
    {
        snprintf(p, sizeof(p), "%s/%s_top_funcs.tsv", dir, tag);
        f = fopen(p, "r");
        if (f)
        {
            while (fgets(line, sizeof(line), f))
            {
                char unit[64], fn[128];
                uint32_t tb = 0;
                uint64_t mt = 0, lm = 0, w4 = 0, b16 = 0, b16c = 0, lb16 = 0, lb16c = 0;
                if (sscanf(line, "%63s\t%127s\t%u\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64 "\t%" SCNu64,
                           unit, fn, &tb, &mt, &lm, &w4, &b16, &b16c, &lb16, &lb16c) == 10 &&
                    strcmp(fn, focus_fn) == 0)
                {
                    hr->stat_loop_bb16_ch = pct(lb16c, lm);
                    break;
                }
            }
            fclose(f);
        }
    }
    return got_dyn;
}

int main(int argc, char** argv)
{
    if (argc != 2) { fprintf(stderr, "usage: %s <results_dir>\n", argv[0]); return 2; }
    const char* dir = argv[1];
    Row5321 rows[7];
    HistRow ch[7][NBKT], zh[7][NBKT];
    CopyExtra ex[7], extot = { 0 };
    Row5321 tot = { 0 };
    HistRow ctot[NBKT] = { 0 }, ztot[NBKT] = { 0 };

    for (int i = 0; i < 7; i++)
    {
        load_5321(dir, CORPORA[i], &rows[i]);
        load_5287(dir, CORPORA[i], ch[i], zh[i]);
        load_summary_extra(dir, CORPORA[i], &ex[i]);
        tot.units += rows[i].units; tot.funcs += rows[i].funcs;
        tot.total_mops += rows[i].total_mops; tot.emitted_mops += rows[i].emitted_mops;
        tot.text_bytes += rows[i].text_bytes; tot.text_bytes_5239 += rows[i].text_bytes_5239;
        tot.r1_d1_same += rows[i].r1_d1_same; tot.r1_d2_same += rows[i].r1_d2_same;
        tot.r1_d3_same += rows[i].r1_d3_same; tot.r1_gt3_bb16_same += rows[i].r1_gt3_bb16_same;
        tot.r1_gt3_dm16_same += rows[i].r1_gt3_dm16_same; tot.r1_gt3_unl_same += rows[i].r1_gt3_unl_same;
        tot.r1_d1_diff += rows[i].r1_d1_diff; tot.r1_d2_diff += rows[i].r1_d2_diff;
        tot.r1_d3_diff += rows[i].r1_d3_diff; tot.r1_gt3_bb16_diff += rows[i].r1_gt3_bb16_diff;
        tot.r1_chain_bb16 += rows[i].r1_chain_bb16;
        tot.r2_selfmov64 += rows[i].r2_selfmov64; tot.r2_selfmov32_tot += rows[i].r2_selfmov32_tot;
        tot.r2_selfmov32_red += rows[i].r2_selfmov32_red;
        tot.r3_fwd_win4 += rows[i].r3_fwd_win4; tot.r3_fwd_bb += rows[i].r3_fwd_bb;
        tot.r3_bwd_win4 += rows[i].r3_bwd_win4; tot.r3_bwd_bb += rows[i].r3_bwd_bb;
        tot.r3_lea += rows[i].r3_lea;
        tot.r4_d1 += rows[i].r4_d1; tot.r4_d23 += rows[i].r4_d23;
        tot.r4_gt3 += rows[i].r4_gt3; tot.r4_from_zero += rows[i].r4_from_zero;
        tot.ov5239_mov0 += rows[i].ov5239_mov0; tot.ov5239_cmp0 += rows[i].ov5239_cmp0;
        tot.ov5239_disp0 += rows[i].ov5239_disp0; tot.ov5239_disp8 += rows[i].ov5239_disp8;
        tot.ov5239_imm8 += rows[i].ov5239_imm8; tot.ov5239_rel8 += rows[i].ov5239_rel8;
        tot.ov5300_end_cap += rows[i].ov5300_end_cap; tot.ov5300_cap_mops += rows[i].ov5300_cap_mops;
        tot.ov5302_dead_mops += rows[i].ov5302_dead_mops;
        tot.u_win4_gross += rows[i].u_win4_gross; tot.u_win4_resid_cap += rows[i].u_win4_resid_cap;
        tot.u_win4_resid_all += rows[i].u_win4_resid_all;
        tot.u_bb16_gross += rows[i].u_bb16_gross; tot.u_bb16_resid_cap += rows[i].u_bb16_resid_cap;
        tot.u_bb16_resid_all += rows[i].u_bb16_resid_all;
        tot.u_bb16_chain_gross += rows[i].u_bb16_chain_gross;
        tot.u_bb16_chain_resid_cap += rows[i].u_bb16_chain_resid_cap;
        tot.u_bb16_opt_resid_cap += rows[i].u_bb16_opt_resid_cap;
        tot.u_win4_resid_bytes += rows[i].u_win4_resid_bytes;
        tot.u_win4_resid_bytes5239 += rows[i].u_win4_resid_bytes5239;
        tot.u_bb16_resid_bytes += rows[i].u_bb16_resid_bytes;
        tot.u_bb16_resid_bytes5239 += rows[i].u_bb16_resid_bytes5239;
        tot.loop_mops += rows[i].loop_mops; tot.loop_win4_resid += rows[i].loop_win4_resid;
        tot.loop_bb16_resid += rows[i].loop_bb16_resid; tot.loop_bb16_chain_resid += rows[i].loop_bb16_chain_resid;
        extot.scalar_le8 += ex[i].scalar_le8; extot.inline12_32 += ex[i].inline12_32;
        extot.rep_movsb += ex[i].rep_movsb; extot.inline_fast_8_16 += ex[i].inline_fast_8_16;
        extot.call_stk += ex[i].call_stk; extot.call_arg += ex[i].call_arg;
        extot.assign += ex[i].assign; extot.init_mem += ex[i].init_mem;
        extot.local_st += ex[i].local_st; extot.sret += ex[i].sret;
        extot.ld128_cnt += ex[i].ld128_cnt; extot.ld128_mops += ex[i].ld128_mops; extot.ld128_bytes += ex[i].ld128_bytes;
        extot.alias_extra += ex[i].alias_extra; extot.l2l_all += ex[i].l2l_all; extot.l2l_same += ex[i].l2l_same;
        extot.r3_fwd_unp += ex[i].r3_fwd_unp; extot.r3_bwd_unp += ex[i].r3_bwd_unp;
        for (int b = 0; b < NBKT; b++)
        {
            add_hist(&ctot[b], &ch[i][b]);
            add_hist(&ztot[b], &zh[i][b]);
        }
    }

    printf("## TABLE A1: #5321 Disjoint Gross vs Residual (Post-#5239/#5300/#5302) Decision Gate\n\n");
    printf("| Corpus | TUs | Funcs | Total mops | `.text` B | Win4 gross | Win4 resid | BB16 gross | BB16 resid | BB16+chain resid | BB16 opt ceil | Static loops (BB16+ch) | `.text` saved (BB16 dir: stock / #5239) | Gate (>=8%%) |\n");
    printf("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |\n");
    int pass_5321_direct = 0, pass_5321_chain = 0;
    for (int i = 0; i <= 7; i++)
    {
        const Row5321* r = (i < 7) ? &rows[i] : &tot;
        const char* name = (i < 7) ? r->corpus : "**7-corpus total**";
        const double bb16_p = pct(r->u_bb16_resid_cap, r->total_mops);
        const double ch_p = pct(r->u_bb16_chain_resid_cap, r->total_mops);
        if (i < 7 && bb16_p >= 8.0) pass_5321_direct++;
        if (i < 7 && ch_p >= 8.0) pass_5321_chain++;
        printf("| %s | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " (%.2f%%) | %" PRIu64 " (%.2f%%) | %" PRIu64 " (%.2f%%) | %" PRIu64 " (%.2f%%) | %" PRIu64 " (%.2f%%) | %" PRIu64 " (%.2f%%) | %.2f%% | %.2f%% / %.2f%% | %s |\n",
               name, r->units, r->funcs, r->total_mops, r->text_bytes,
               r->u_win4_gross, pct(r->u_win4_gross, r->total_mops),
               r->u_win4_resid_cap, pct(r->u_win4_resid_cap, r->total_mops),
               r->u_bb16_gross, pct(r->u_bb16_gross, r->total_mops),
               r->u_bb16_resid_cap, bb16_p,
               r->u_bb16_chain_resid_cap, ch_p,
               r->u_bb16_opt_resid_cap, pct(r->u_bb16_opt_resid_cap, r->total_mops),
               pct(r->loop_bb16_chain_resid, r->loop_mops),
               pct(r->u_bb16_resid_bytes, r->text_bytes),
               pct(r->u_bb16_resid_bytes5239, r->text_bytes_5239),
               (i < 7) ? (ch_p >= 8.0 ? "PASS" : "NO-GO") : "-");
    }
    printf("\n#5321 corpora >= 8%%: direct=%d/7, chained=%d/7\n\n", pass_5321_direct, pass_5321_chain);

    printf("## TABLE A2: #5321 Rule 1 STORE_DISP -> LOAD_DISP by Distance (Same-Reg Elide / Diff-Reg Downgrade)\n\n");
    printf("| Corpus | d=1 same/diff | d=2 same/diff | d=3 same/diff | d>3 BB16-LRU same/diff | d>3 BB16-DM same | d>3 Unlim same | Chained elide (BB16) | Alias-oracle extra | Load->Load BB16 (same) |\n");
    printf("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |\n");
    for (int i = 0; i <= 7; i++)
    {
        const Row5321* r = (i < 7) ? &rows[i] : &tot;
        const CopyExtra* e = (i < 7) ? &ex[i] : &extot;
        const char* name = (i < 7) ? r->corpus : "**Total**";
        printf("| %s | %" PRIu64 " / %" PRIu64 " | %" PRIu64 " / %" PRIu64 " | %" PRIu64 " / %" PRIu64 " | %" PRIu64 " / %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " (%.2f%%) | %" PRIu64 " (%.3f%%) | %" PRIu64 " (%" PRIu64 ") |\n",
               name, r->r1_d1_same, r->r1_d1_diff, r->r1_d2_same, r->r1_d2_diff,
               r->r1_d3_same, r->r1_d3_diff, r->r1_gt3_bb16_same, r->r1_gt3_bb16_diff,
               r->r1_gt3_dm16_same, r->r1_gt3_unl_same, r->r1_chain_bb16, pct(r->r1_chain_bb16, r->total_mops),
               e->alias_extra, pct(e->alias_extra, r->total_mops), e->l2l_all, e->l2l_same);
    }

    printf("\n## TABLE A3: #5321 Rules 2, 3, 4 and Rule 5 Overlaps (#5239 / #5300 / #5302)\n\n");
    printf("| Corpus | self64 | self32 (red/tot) | fwd-cp (w4/bb/unp) | bwd-rt (w4/bb/unp) | lea | dead-st (d1/d2-3/>3/zero) | #5239 B saved | #5300 cap mops | #5302 dead mops |\n");
    printf("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |\n");
    for (int i = 0; i <= 7; i++)
    {
        const Row5321* r = (i < 7) ? &rows[i] : &tot;
        const CopyExtra* e = (i < 7) ? &ex[i] : &extot;
        const char* name = (i < 7) ? r->corpus : "**Total**";
        printf("| %s | %" PRIu64 " | %" PRIu64 "/%" PRIu64 " | %" PRIu64 "/%" PRIu64 "/%" PRIu64 " | %" PRIu64 "/%" PRIu64 "/%" PRIu64 " | %" PRIu64 " | %" PRIu64 "/%" PRIu64 "/%" PRIu64 "/%" PRIu64 " | %.2f%% | %" PRIu64 " (%.2f%%) | %" PRIu64 " (%.2f%%) |\n",
               name, r->r2_selfmov64, r->r2_selfmov32_red, r->r2_selfmov32_tot,
               r->r3_fwd_win4, r->r3_fwd_bb, e->r3_fwd_unp,
               r->r3_bwd_win4, r->r3_bwd_bb, e->r3_bwd_unp, r->r3_lea,
               r->r4_d1, r->r4_d23, r->r4_gt3, r->r4_from_zero,
               pct(r->text_bytes - r->text_bytes_5239, r->text_bytes),
               r->ov5300_cap_mops, pct(r->ov5300_cap_mops, r->total_mops),
               r->ov5302_dead_mops, pct(r->ov5302_dead_mops, r->total_mops));
    }

    printf("\n## TABLE A4: #5321 Hot-Loop Static & Dynamic (perf cycles:u @ 8 kHz) IP-to-Mop Join\n\n");
    printf("| Workload / Focus Function | Matched Cycles | Static Loop (BB16+ch) | Dynamic Win4 resid | Dynamic BB16 direct | Dynamic BB16+chain | Dynamic BB16 diff-reload | Dynamic #5302 | Gate (>=10%%) |\n");
    printf("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |\n");
    const struct { const char* tag; const char* label; const char* fn; } hots[4] = {
        { "sqlite3_st", "SQLite `speedtest1 --size 15 --memdb` (all `sqlite3.c`)", NULL },
        { "sqlite3_vdbe", "SQLite `sqlite3VdbeExec` alone (26.4% of cycles)", "sqlite3VdbeExec" },
        { "lua_hot", "Lua 5.4.8 5-script suite x400 (all 33 units)", NULL },
        { "lua_vexec", "Lua `luaV_execute` (`lvm.c`) alone (45.6% of cycles)", "luaV_execute" }
    };
    for (int i = 0; i < 4; i++)
    {
        HotRow hr;
        if (load_hot_row(dir, hots[i].tag, hots[i].label, hots[i].fn, &hr))
        {
            printf("| %s | %" PRIu64 " | %.2f%% | %.2f%% | %.2f%% | %.2f%% | %.2f%% | %.2f%% | %s |\n",
                   hr.label, hr.matched_cycles, hr.stat_loop_bb16_ch,
                   hr.dyn_win4, hr.dyn_bb16_dir, hr.dyn_bb16_ch, hr.dyn_bb16_diff, hr.dyn_5302,
                   (hr.dyn_bb16_ch >= 10.0) ? "PASS" : "NO-GO");
        }
    }

    printf("\n## TABLE B1: #5287 16-511 B Struct Copies + Local Zero-Inits (Post-#5356) Decision Gate\n\n");
    printf("| Corpus | 16-511B Cnt (copy/zero) | Today mops (%%m) | Today `.text` B (%%B) | AVX-512 insns (d%%m) | AVX-512 8B-lane mops (d%%m) | AVX-512 B (d%%B) | AVX disp32 ovf | SSE2 `movups` mops (d%%m) | SSE2 B (d%%B) | Gate (>=3%%B or >=2%%m) |\n");
    printf("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |\n");
    int pass_5287 = 0;
    HistRow grand_c16 = { 0 }, grand_z16 = { 0 };
    for (int i = 0; i <= 7; i++)
    {
        HistRow c16 = { 0 }, z16 = { 0 }, all16 = { 0 };
        const Row5321* r = (i < 7) ? &rows[i] : &tot;
        const char* name = (i < 7) ? r->corpus : "**7-corpus total**";
        if (i < 7)
        {
            for (int b = 1; b <= 12; b++)
            {
                add_hist(&c16, &ch[i][b]);
                add_hist(&z16, &zh[i][b]);
            }
            add_hist(&grand_c16, &c16);
            add_hist(&grand_z16, &z16);
        }
        else
        {
            c16 = grand_c16; z16 = grand_z16;
        }
        add_hist(&all16, &c16);
        add_hist(&all16, &z16);
        const double mp = pct(all16.mops_today, r->total_mops);
        const double bp = pct(all16.bytes_today, r->text_bytes);
        const bool ok = (bp >= 3.0 || mp >= 2.0);
        if (i < 7 && ok) pass_5287++;
        printf("| %s | %" PRIu64 " (%" PRIu64 "/%" PRIu64 ") | %" PRIu64 " (%.2f%%) | %" PRIu64 " (%.2f%%) | %" PRIu64 " (%+.2f%%) | %" PRIu64 " (%+.2f%%) | %" PRIu64 " (%+.2f%%) | %" PRIu64 " | %" PRIu64 " (%+.2f%%) | %" PRIu64 " (%+.2f%%) | %s |\n",
               name, all16.count, c16.count, z16.count,
               all16.mops_today, mp, all16.bytes_today, bp,
               all16.avx_insns, 100.0 * ((double)all16.avx_insns - (double)all16.mops_today) / (double)r->total_mops,
               all16.avx_mops_8b, 100.0 * ((double)all16.avx_mops_8b - (double)all16.mops_today) / (double)r->total_mops,
               all16.avx_bytes, 100.0 * ((double)all16.avx_bytes - (double)all16.bytes_today) / (double)r->text_bytes,
               all16.avx_disp32_ops,
               all16.sse_mops, 100.0 * ((double)all16.sse_mops - (double)all16.mops_today) / (double)r->total_mops,
               all16.sse_bytes_stock, 100.0 * ((double)all16.sse_bytes_stock - (double)all16.bytes_today) / (double)r->text_bytes,
               (i < 7) ? (ok ? "PASS" : "NO-GO") : "-");
    }
    printf("\n#5287 corpora passing (>=3%% .text or >=2%% mops): %d/7\n\n", pass_5287);

    printf("## TABLE B2: #5287 7-Corpus Combined Size Histogram (Struct Copies vs Local Zero-Inits)\n\n");
    printf("| Size Bucket | Copy Cnt | Copy Mops | Copy B | Copy AVX B | Copy SSE B | Zero Cnt | Zero Mops | Zero B | Zero AVX B | Zero SSE B |\n");
    printf("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |\n");
    for (int b = 0; b < NBKT; b++)
    {
        printf("| %s | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " |\n",
               BKTS[b], ctot[b].count, ctot[b].mops_today, ctot[b].bytes_today, ctot[b].avx_bytes, ctot[b].sse_bytes_stock,
               ztot[b].count, ztot[b].mops_today, ztot[b].bytes_today, ztot[b].avx_bytes, ztot[b].sse_bytes_stock);
    }
    printf("| **16..511 subtotal** | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " |\n",
           grand_c16.count, grand_c16.mops_today, grand_c16.bytes_today, grand_c16.avx_bytes, grand_c16.sse_bytes_stock,
           grand_z16.count, grand_z16.mops_today, grand_z16.bytes_today, grand_z16.avx_bytes, grand_z16.sse_bytes_stock);

    printf("\n## TABLE B3: #5287 Copy Subsites & Emission Paths (All Sizes) + Separate `ldouble`/`i128` 16 B\n\n");
    printf("| Corpus | `inline_fast_8_16` | `inline12..32` | `rep_movsb` | `scalar<=8` | `init_mem` | `call_arg` | `local_st` | `assign` | `call_stk` | `sret` | `ldouble/i128` (cnt/B) |\n");
    printf("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |\n");
    for (int i = 0; i <= 7; i++)
    {
        const CopyExtra* e = (i < 7) ? &ex[i] : &extot;
        const char* name = (i < 7) ? CORPORA[i] : "**Total**";
        printf("| %s | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " | %" PRIu64 " (%" PRIu64 " B) |\n",
               name, e->inline_fast_8_16, e->inline12_32, e->rep_movsb, e->scalar_le8,
               e->init_mem, e->call_arg, e->local_st, e->assign, e->call_stk, e->sret,
               e->ld128_cnt, e->ld128_bytes);
    }

    printf("\n## TABLE B4: #5287 Hybrid vs Pure Codegen Strategy Comparison (16-511 B, Exact from Histogram Buckets)\n\n");
    printf("| Corpus | Today 16-511B mops / B | S1: Baseline SSE2 (16-32B cp, 16-64B zr) d%%m / d%%B | S2: Hybrid (16-24B SSE2 + 32-64B AVX cp + 32-511B AVX zr + >64B rep movsb) d%%m(8B/ins) / d%%B | S3: Pure AVX-512 (all 16-511B) d%%m(8B/ins) / d%%B |\n");
    printf("| --- | ---: | ---: | ---: | ---: |\n");
    uint64_t g_tm = 0, g_tb = 0, g_s1_m = 0, g_s1_b = 0, g_s2_m8 = 0, g_s2_mi = 0, g_s2_b = 0, g_s3_m8 = 0, g_s3_mi = 0, g_s3_b = 0;
    for (int i = 0; i <= 7; i++)
    {
        const Row5321* r = (i < 7) ? &rows[i] : &tot;
        const char* name = (i < 7) ? r->corpus : "**7-corpus total**";
        uint64_t tm = 0, tb = 0, s1_m = 0, s1_b = 0, s2_m8 = 0, s2_mi = 0, s2_b = 0, s3_m8 = 0, s3_mi = 0, s3_b = 0;
        if (i < 7)
        {
            for (int b = 1; b <= 12; b++)
            {
                const HistRow* c = &ch[i][b];
                const HistRow* z = &zh[i][b];
                tm += c->mops_today + z->mops_today;
                tb += c->bytes_today + z->bytes_today;
                // S1: Baseline SSE2 for 16..32B copies (b=1..5) and 16..64B zero-inits (b=1..9); keep today otherwise
                s1_m += (b <= 5 ? c->sse_mops : c->mops_today) + (b <= 9 ? z->sse_mops : z->mops_today);
                s1_b += (b <= 5 ? c->sse_bytes_stock : c->bytes_today) + (b <= 9 ? z->sse_bytes_stock : z->bytes_today);
                // S2: Hybrid: 16..24B (b=1..3) SSE2; copies 25..64B (b=4..9) AVX-512, 65..511B (b=10..12) keep rep movsb;
                //     zero-inits 25..511B (b=4..12) AVX-512 vpxorq
                const uint64_t cm8 = (b <= 3) ? c->sse_mops : ((b <= 9) ? c->avx_mops_8b : c->mops_today);
                const uint64_t cmi = (b <= 3) ? c->sse_mops : ((b <= 9) ? c->avx_insns : c->mops_today);
                const uint64_t cb  = (b <= 3) ? c->sse_bytes_stock : ((b <= 9) ? c->avx_bytes : c->bytes_today);
                const uint64_t zm8 = (b <= 3) ? z->sse_mops : z->avx_mops_8b;
                const uint64_t zmi = (b <= 3) ? z->sse_mops : z->avx_insns;
                const uint64_t zb  = (b <= 3) ? z->sse_bytes_stock : z->avx_bytes;
                s2_m8 += cm8 + zm8; s2_mi += cmi + zmi; s2_b += cb + zb;
                // S3: Pure AVX-512 across all 16..511B
                s3_m8 += c->avx_mops_8b + z->avx_mops_8b;
                s3_mi += c->avx_insns + z->avx_insns;
                s3_b  += c->avx_bytes + z->avx_bytes;
            }
            g_tm += tm; g_tb += tb; g_s1_m += s1_m; g_s1_b += s1_b;
            g_s2_m8 += s2_m8; g_s2_mi += s2_mi; g_s2_b += s2_b;
            g_s3_m8 += s3_m8; g_s3_mi += s3_mi; g_s3_b += s3_b;
        }
        else
        {
            tm = g_tm; tb = g_tb; s1_m = g_s1_m; s1_b = g_s1_b;
            s2_m8 = g_s2_m8; s2_mi = g_s2_mi; s2_b = g_s2_b;
            s3_m8 = g_s3_m8; s3_mi = g_s3_mi; s3_b = g_s3_b;
        }
        printf("| %s | %" PRIu64 " / %" PRIu64 " | %+.2f%% / %+.2f%% | %+.2f%% (%+.2f%%) / %+.2f%% | %+.2f%% (%+.2f%%) / %+.2f%% |\n",
               name, tm, tb,
               100.0 * ((double)s1_m - (double)tm) / (double)r->total_mops,
               100.0 * ((double)s1_b - (double)tb) / (double)r->text_bytes,
               100.0 * ((double)s2_m8 - (double)tm) / (double)r->total_mops,
               100.0 * ((double)s2_mi - (double)tm) / (double)r->total_mops,
               100.0 * ((double)s2_b - (double)tb) / (double)r->text_bytes,
               100.0 * ((double)s3_m8 - (double)tm) / (double)r->total_mops,
               100.0 * ((double)s3_mi - (double)tm) / (double)r->total_mops,
               100.0 * ((double)s3_b - (double)tb) / (double)r->text_bytes);
    }

    return 0;
}
