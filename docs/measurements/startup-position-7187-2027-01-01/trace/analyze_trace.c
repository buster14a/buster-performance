// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone C17 offline analyzer for Buster #7187 matched F/B/L position fault trace.
// Consumes only text evidence files (records/, lists/, elf/) with zero binary dependencies.
#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 4096
#define MAX_ROUNDS 24
#define MAX_PADS 3
#define MAX_KINDS 3
#define MAX_SITES 256
#define MAX_FIXED_SEQ 128

static void die(const char* msg, const char* ctx)
{
    fprintf(stderr, "analyze_trace error: %s (%s)\n", msg, ctx ? ctx : "-");
    exit(2);
}

static FILE* must_open(const char* path, const char* mode)
{
    FILE* f = fopen(path, mode);
    if (!f)
    {
        die("fopen failed", path);
    }
    return f;
}

static int pad_index(int pad)
{
    int idx = -1;
    if (pad == 0)
    {
        idx = 0;
    }
    else if (pad == 3168)
    {
        idx = 1;
    }
    else if (pad == 3696)
    {
        idx = 2;
    }
    return idx;
}

static int kind_index(char k)
{
    int idx = -1;
    if (k == 'F')
    {
        idx = 0;
    }
    else if (k == 'B')
    {
        idx = 1;
    }
    else if (k == 'L')
    {
        idx = 2;
    }
    return idx;
}

static int order_index(const char* ord)
{
    static const char* const orders[6] = { "FBL", "FLB", "BFL", "BLF", "LFB", "LBF" };
    int idx = -1;
    for (int i = 0; i < 6; i += 1)
    {
        if (strcmp(ord, orders[i]) == 0)
        {
            idx = i;
            break;
        }
    }
    return idx;
}

static int copy_index(const char* cname)
{
    int idx = -1;
    if (strncmp(cname, "a00c0", 5) == 0 && cname[5] >= '0' && cname[5] <= '3' && cname[6] == '\0')
    {
        idx = cname[5] - '0';
    }
    return idx;
}

static int cmp_long(const void* a, const void* b)
{
    long va = *(const long*)a;
    long vb = *(const long*)b;
    return (va > vb) - (va < vb);
}

static double median_of(const long* arr, int n)
{
    long tmp[MAX_ROUNDS];
    if (n <= 0 || n > MAX_ROUNDS)
    {
        die("bad median count", "-");
    }
    memcpy(tmp, arr, (size_t)n * sizeof(long));
    qsort(tmp, (size_t)n, sizeof(long), cmp_long);
    double med = 0.0;
    if (n % 2 == 1)
    {
        med = (double)tmp[n / 2];
    }
    else
    {
        med = 0.5 * (double)(tmp[n / 2 - 1] + tmp[n / 2]);
    }
    return med;
}

static double exact_two_sided_sign_p(int neg, int pos)
{
    int n = neg + pos;
    double p = 1.0;
    if (n > 0)
    {
        int k = neg < pos ? neg : pos;
        double sum = 0.0;
        for (int i = 0; i <= k; i += 1)
        {
            double log_term = lgamma((double)(n + 1)) - lgamma((double)(i + 1)) -
                              lgamma((double)(n - i + 1)) - (double)n * log(2.0);
            sum += exp(log_term);
        }
        p = 2.0 * sum;
        if (p > 1.0)
        {
            p = 1.0;
        }
    }
    return p;
}

typedef struct TargetCell TargetCell;
struct TargetCell
{
    int seen;
    char order[8];
    int copy_idx;
    int tpos;
    int child_idx;
    long wait4;
    long perf_total;
    long delta;
    long pre_total;
    long pre_user;
    long pre_kernel;
    long post_total;
    long post_user;
    long post_kernel;
    long fixed_text;
    long fixed_ro;
    long fixed_bss;
    long fixed_other;
    long var_stack_u;
    long var_stack_k;
    long var_other;
};

typedef struct SiteCount SiteCount;
struct SiteCount
{
    char key[512];
    int count_all;
    int count_pos1;
    int count_pos2;
    int count_pos3p;
    int count_F_target;
    int count_B_target;
    int count_L_target;
};

typedef struct SiteTable SiteTable;
struct SiteTable
{
    int count;
    SiteCount rows[MAX_SITES];
};

static SiteCount* get_site(SiteTable* st, const char* key)
{
    SiteCount* res = NULL;
    for (int i = 0; i < st->count; i += 1)
    {
        if (strcmp(st->rows[i].key, key) == 0)
        {
            res = &st->rows[i];
            break;
        }
    }
    if (!res)
    {
        if (st->count >= MAX_SITES)
        {
            die("SiteTable overflow", key);
        }
        res = &st->rows[st->count];
        memset(res, 0, sizeof(*res));
        snprintf(res->key, sizeof(res->key), "%s", key);
        st->count += 1;
    }
    return res;
}

typedef struct FixedEvent FixedEvent;
struct FixedEvent
{
    char misc;
    char cat[32];
    char sec[48];
    uint64_t addr;
    uint64_t ip;
    char sym[200];
};

static void verify_lists(const char* lists_dir)
{
    static const int pads[3] = { 0, 3168, 3696 };
    static const int exp_len[3] = { 23, 25, 28 };
    static const int exp_L_pos[3] = { 17, 17, 20 };
    static const char kinds[3] = { 'F', 'B', 'L' };

    for (int p = 0; p < 3; p += 1)
    {
        for (int k = 0; k < 3; k += 1)
        {
            char path[512];
            snprintf(path, sizeof(path), "%s/%c0-%d", lists_dir, kinds[k], pads[p]);
            FILE* f = must_open(path, "r");
            char line[MAX_LINE];
            char prev[MAX_LINE] = { 0 };
            int n = 0;
            int found_pos = 0;
            while (fgets(line, sizeof(line), f))
            {
                size_t len = strlen(line);
                while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
                {
                    line[--len] = '\0';
                }
                if (len != 108)
                {
                    die("list line != 108 bytes", path);
                }
                if (n > 0 && strcmp(prev, line) >= 0)
                {
                    die("list not strictly sorted", path);
                }
                snprintf(prev, sizeof(prev), "%s", line);
                n += 1;
                if (strstr(line, "/single-exec/00162.c") != NULL)
                {
                    if (found_pos != 0)
                    {
                        die("duplicate target 00162.c", path);
                    }
                    found_pos = n;
                }
            }
            fclose(f);
            int want_pos = (k == 0) ? 1 : (k == 1 ? 2 : exp_L_pos[p]);
            if (n != exp_len[p] || found_pos != want_pos)
            {
                die("list length or target position mismatch", path);
            }
        }
    }
}

int main(int argc, char** argv)
{
    if (argc != 5)
    {
        fprintf(stderr, "usage: analyze_trace RECORDS_DIR LISTS_DIR ELF_DIR OUT_TABLES_DIR\n");
        return 2;
    }
    const char* rec_dir = argv[1];
    const char* lists_dir = argv[2];
    (void)argv[3]; // reserved for future direct ELF validation
    const char* out_dir = argv[4];

    verify_lists(lists_dir);

    static const int pads[3] = { 0, 3168, 3696 };
    static const int exp_len[3] = { 23, 25, 28 };
    static const char kinds[3] = { 'F', 'B', 'L' };
    static const char* const orders[6] = { "FBL", "FLB", "BFL", "BLF", "LFB", "LBF" };

    // 1. Verify runs.tsv: 216 runs, zero lost events, exact balance across order x copy_slot x triplet_pos
    char path[512];
    char line[MAX_LINE];
    snprintf(path, sizeof(path), "%s/runs.tsv", rec_dir);
    FILE* fr = must_open(path, "r");
    if (!fgets(line, sizeof(line), fr))
    {
        die("empty runs.tsv", path);
    }
    int nruns = 0;
    int bal_ord_copy[3][6][4];
    int bal_tpos[3][3][3];
    long self_min_sum[3][3];
    int self_min_n[3][3];
    memset(bal_ord_copy, 0, sizeof(bal_ord_copy));
    memset(bal_tpos, 0, sizeof(bal_tpos));
    memset(self_min_sum, 0, sizeof(self_min_sum));
    memset(self_min_n, 0, sizeof(self_min_n));
    long total_lost = 0;
    long total_lost_samples = 0;

    while (fgets(line, sizeof(line), fr))
    {
        char blk[32], ord[8], cname[16], lsha[80];
        char lk = 0;
        int pad = 0, rnd = 0, tpos = 0, cnt = 0, tidx = 0, lpid = 0;
        int nforks = 0, nexecs = 0, nexits = 0;
        unsigned long long cino = 0;
        long smin = 0, smaj = 0, cmin = 0, cmaj = 0, plost = 0, plost_s = 0, psamp = 0;
        if (sscanf(line, "%31s %d %d %7s %d %c %15s %llu %d %d %79s %d %ld %ld %ld %ld %ld %ld %d %d %d %ld",
                   blk, &pad, &rnd, ord, &tpos, &lk, cname, &cino, &cnt, &tidx, lsha, &lpid,
                   &smin, &smaj, &cmin, &cmaj, &plost, &plost_s, &nforks, &nexecs, &nexits, &psamp) != 22)
        {
            die("bad runs.tsv line", line);
        }
        int pi = pad_index(pad);
        int ki = kind_index(lk);
        int oi = order_index(ord);
        int ci = copy_index(cname);
        if (pi < 0 || ki < 0 || oi < 0 || ci < 0 || rnd < 0 || rnd >= MAX_ROUNDS || tpos < 0 || tpos > 2)
        {
            die("runs.tsv index out of bounds", line);
        }
        if (cnt != exp_len[pi] || smaj != 0 || cmaj != 0 || plost != 0 || plost_s != 0 ||
            nforks != cnt || nexecs != cnt || nexits != cnt)
        {
            die("runs.tsv integrity check failed", line);
        }
        total_lost += plost;
        total_lost_samples += plost_s;
        bal_ord_copy[pi][oi][ci] += 1;
        bal_tpos[pi][ki][tpos] += 1;
        self_min_sum[pi][ki] += smin;
        self_min_n[pi][ki] += 1;
        nruns += 1;
    }
    fclose(fr);
    if (nruns != 216)
    {
        die("expected 216 runs", path);
    }
    for (int p = 0; p < 3; p += 1)
    {
        for (int o = 0; o < 6; o += 1)
        {
            for (int c = 0; c < 4; c += 1)
            {
                // 3 runs (F, B, L) per matched round; each (order, copy) occurs once per pad -> 3
                if (bal_ord_copy[p][o][c] != 3)
                {
                    die("order x copy balance broken", path);
                }
            }
        }
        for (int k = 0; k < 3; k += 1)
        {
            for (int tp = 0; tp < 3; tp += 1)
            {
                if (bal_tpos[p][k][tp] != 8)
                {
                    die("triplet position balance broken", path);
                }
            }
        }
    }

    // 2. Check launcher-libc-windows.tsv across all 216 runs
    snprintf(path, sizeof(path), "%s/launcher-libc-windows.tsv", rec_dir);
    FILE* flw = must_open(path, "r");
    if (!fgets(line, sizeof(line), flw))
    {
        die("empty launcher-libc-windows.tsv", path);
    }
    int n_lw = 0;
    int lw_hit_0e = 0, lw_hit_10 = 0, lw_hit_11 = 0, lw_hit_12 = 0;
    while (fgets(line, sizeof(line), flw))
    {
        char blk[32];
        char lk = 0;
        int pad = 0, rnd = 0, lpid = 0, h0e = 0, h10 = 0, h11 = 0, h12 = 0;
        uint64_t mask = 0;
        if (sscanf(line, "%31s %d %d %c %d 0x%" SCNx64 " %d %d %d %d",
                   blk, &pad, &rnd, &lk, &lpid, &mask, &h0e, &h10, &h11, &h12) != 10)
        {
            die("bad launcher-libc-windows line", line);
        }
        lw_hit_0e += h0e;
        lw_hit_10 += h10;
        lw_hit_11 += h11;
        lw_hit_12 += h12;
        n_lw += 1;
    }
    fclose(flw);
    if (n_lw != 216)
    {
        die("launcher-libc-windows row count != 216", path);
    }

    // 3. Parse all 5,472 children across children-p{0,3168,3696}.tsv
    TargetCell targets[3][MAX_ROUNDS][3];
    memset(targets, 0, sizeof(targets));

    int total_children = 0;
    int delta_eq_1 = 0;
    int delta_other = 0;
    int pos1_total = 0, pos1_pre2 = 0, pos1_pre_other = 0;
    int pos2_total = 0, pos2_pre1 = 0, pos2_pre_other = 0;
    int pos3p_total = 0, pos3p_pre1 = 0, pos3p_pre_other = 0;

    int filler_pos1_total = 0, filler_pos1_pre2 = 0;
    int filler_pos2_total = 0, filler_pos2_pre1 = 0;
    int filler_pos3p_total = 0, filler_pos3p_pre1 = 0;

    for (int p = 0; p < 3; p += 1)
    {
        snprintf(path, sizeof(path), "%s/children-p%d.tsv", rec_dir, pads[p]);
        FILE* fc = must_open(path, "r");
        if (!fgets(line, sizeof(line), fc))
        {
            die("empty children file", path);
        }
        int rows_p = 0;
        while (fgets(line, sizeof(line), fc))
        {
            char blk[32], ord[8], cname[16], sbase[64];
            char lk = 0;
            int pad = 0, rnd = 0, tpos = 0, cidx = 0, is_t = 0, cpid = 0;
            long wmin = 0, wmaj = 0, ptot = 0, delta = 0;
            long long obytes = 0;
            long pre = 0, preU = 0, preK = 0, post = 0, postU = 0, postK = 0;
            long ftxt = 0, fro = 0, fbss = 0, foth = 0, vsu = 0, vsk = 0, voth = 0;
            if (sscanf(line, "%31s %d %d %7s %d %c %15s %d %d %63s %d %ld %ld %lld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld",
                       blk, &pad, &rnd, ord, &tpos, &lk, cname, &cidx, &is_t, sbase, &cpid,
                       &wmin, &wmaj, &obytes, &ptot, &delta,
                       &pre, &preU, &preK, &post, &postU, &postK,
                       &ftxt, &fro, &fbss, &foth, &vsu, &vsk, &voth) != 29)
            {
                die("bad children row", line);
            }
            if (pad != pads[p] || wmaj != 0 || obytes <= 0 ||
                pre != preU + preK || post != postU + postK ||
                ptot != pre + post ||
                post != ftxt + fro + fbss + foth + vsu + vsk + voth ||
                delta != wmin - ptot)
            {
                die("children internal arithmetic mismatch", line);
            }
            total_children += 1;
            rows_p += 1;
            if (delta == 1)
            {
                delta_eq_1 += 1;
            }
            else
            {
                delta_other += 1;
            }

            if (cidx == 1)
            {
                pos1_total += 1;
                if (pre == 2) pos1_pre2 += 1;
                else pos1_pre_other += 1;
                if (!is_t)
                {
                    filler_pos1_total += 1;
                    if (pre == 2) filler_pos1_pre2 += 1;
                }
            }
            else if (cidx == 2)
            {
                pos2_total += 1;
                if (pre == 1) pos2_pre1 += 1;
                else pos2_pre_other += 1;
                if (!is_t)
                {
                    filler_pos2_total += 1;
                    if (pre == 1) filler_pos2_pre1 += 1;
                }
            }
            else
            {
                pos3p_total += 1;
                if (pre == 1) pos3p_pre1 += 1;
                else pos3p_pre_other += 1;
                if (!is_t)
                {
                    filler_pos3p_total += 1;
                    if (pre == 1) filler_pos3p_pre1 += 1;
                }
            }

            if (is_t)
            {
                int ki = kind_index(lk);
                TargetCell* tc = &targets[p][rnd][ki];
                if (tc->seen)
                {
                    die("duplicate target cell", line);
                }
                tc->seen = 1;
                snprintf(tc->order, sizeof(tc->order), "%s", ord);
                tc->copy_idx = copy_index(cname);
                tc->tpos = tpos;
                tc->child_idx = cidx;
                tc->wait4 = wmin;
                tc->perf_total = ptot;
                tc->delta = delta;
                tc->pre_total = pre;
                tc->pre_user = preU;
                tc->pre_kernel = preK;
                tc->post_total = post;
                tc->post_user = postU;
                tc->post_kernel = postK;
                tc->fixed_text = ftxt;
                tc->fixed_ro = fro;
                tc->fixed_bss = fbss;
                tc->fixed_other = foth;
                tc->var_stack_u = vsu;
                tc->var_stack_k = vsk;
                tc->var_other = voth;
            }
        }
        fclose(fc);
        if (rows_p != 24 * 3 * exp_len[p])
        {
            die("unexpected children count for pad", path);
        }
    }
    if (total_children != 5472)
    {
        die("total children != 5472", "-");
    }

    // 4. Parse ALL pre-exec events across all 5,472 children
    SiteTable pre_sites;
    memset(&pre_sites, 0, sizeof(pre_sites));
    for (int p = 0; p < 3; p += 1)
    {
        snprintf(path, sizeof(path), "%s/preexec-p%d.tsv", rec_dir, pads[p]);
        FILE* fp = must_open(path, "r");
        if (!fgets(line, sizeof(line), fp))
        {
            die("empty preexec file", path);
        }
        while (fgets(line, sizeof(line), fp))
        {
            char blk[32], sbase[64], avma[160], ivma[160], isym[128];
            char lk = 0, misc = 0;
            int pad = 0, rnd = 0, cidx = 0, is_t = 0, cpid = 0, seq = 0;
            uint64_t addr = 0, ip = 0;
            if (sscanf(line, "%31s %d %d %c %d %d %63s %d %d %c %" SCNx64 " %" SCNx64 " %159s %159s %127s",
                       blk, &pad, &rnd, &lk, &cidx, &is_t, sbase, &cpid, &seq, &misc,
                       &addr, &ip, avma, ivma, isym) != 15)
            {
                die("bad preexec row", line);
            }
            char key[512];
            snprintf(key, sizeof(key), "%c\t%s\t%s\t%s", misc, avma, ivma, isym);
            SiteCount* sc = get_site(&pre_sites, key);
            sc->count_all += 1;
            if (cidx == 1) sc->count_pos1 += 1;
            else if (cidx == 2) sc->count_pos2 += 1;
            else sc->count_pos3p += 1;
            if (is_t)
            {
                if (lk == 'F') sc->count_F_target += 1;
                else if (lk == 'B') sc->count_B_target += 1;
                else if (lk == 'L') sc->count_L_target += 1;
            }
        }
        fclose(fp);
    }

    // 5. Verify exact fixed post-exec site sequence across ALL 72 target runs per pad (F, B, L)
    //    and collect variable post-exec site frequencies.
    SiteTable var_sites[3];
    memset(var_sites, 0, sizeof(var_sites));
    FixedEvent ref_fixed[3][MAX_FIXED_SEQ];
    int ref_fixed_n[3] = { 0, 0, 0 };
    int fixed_exact_matches[3] = { 0, 0, 0 };
    int fixed_mismatches[3] = { 0, 0, 0 };

    for (int p = 0; p < 3; p += 1)
    {
        for (int half = 0; half < 2; half += 1)
        {
            snprintf(path, sizeof(path), "%s/target-events-p%d-w%s.tsv", rec_dir, pads[p], half == 0 ? "01" : "23");
            FILE* ft = must_open(path, "r");
            if (!fgets(line, sizeof(line), ft))
            {
                die("empty target-events file", path);
            }
            int cur_rnd = -1;
            char cur_lk = 0;
            FixedEvent cur_seq[MAX_FIXED_SEQ];
            int cur_n = 0;

            while (fgets(line, sizeof(line), ft))
            {
                char blk[32], cat[32], sec[48], avma[160], idso[128], isym[200];
                char lk = 0, phase = 0, misc = 0;
                int pad = 0, rnd = 0, cidx = 0, seq = 0;
                uint64_t addr = 0, ip = 0;
                if (sscanf(line, "%31s %d %d %c %d %d %c %c %31s %47s %" SCNx64 " %" SCNx64 " %159s %127s %199s",
                           blk, &pad, &rnd, &lk, &cidx, &seq, &phase, &misc,
                           cat, sec, &addr, &ip, avma, idso, isym) != 15)
                {
                    die("bad target-events row", line);
                }
                if (rnd != cur_rnd || lk != cur_lk)
                {
                    if (cur_rnd >= 0)
                    {
                        if (ref_fixed_n[p] == 0)
                        {
                            ref_fixed_n[p] = cur_n;
                            memcpy(ref_fixed[p], cur_seq, (size_t)cur_n * sizeof(FixedEvent));
                            fixed_exact_matches[p] += 1;
                        }
                        else
                        {
                            int ok = (cur_n == ref_fixed_n[p]);
                            for (int i = 0; ok && i < cur_n; i += 1)
                            {
                                if (cur_seq[i].misc != ref_fixed[p][i].misc ||
                                    cur_seq[i].addr != ref_fixed[p][i].addr ||
                                    cur_seq[i].ip != ref_fixed[p][i].ip ||
                                    strcmp(cur_seq[i].sec, ref_fixed[p][i].sec) != 0)
                                {
                                    ok = 0;
                                }
                            }
                            if (ok) fixed_exact_matches[p] += 1;
                            else fixed_mismatches[p] += 1;
                        }
                    }
                    cur_rnd = rnd;
                    cur_lk = lk;
                    cur_n = 0;
                }
                if (phase == 'E')
                {
                    if (strncmp(cat, "fixed_", 6) == 0)
                    {
                        if (cur_n >= MAX_FIXED_SEQ)
                        {
                            die("too many fixed events", path);
                        }
                        cur_seq[cur_n].misc = misc;
                        snprintf(cur_seq[cur_n].cat, sizeof(cur_seq[cur_n].cat), "%s", cat);
                        snprintf(cur_seq[cur_n].sec, sizeof(cur_seq[cur_n].sec), "%s", sec);
                        cur_seq[cur_n].addr = addr;
                        cur_seq[cur_n].ip = ip;
                        snprintf(cur_seq[cur_n].sym, sizeof(cur_seq[cur_n].sym), "%s", isym);
                        cur_n += 1;
                    }
                    else
                    {
                        char key[512];
                        // Normalize variable site by misc, cat, section, page_from_top or vma class, and ip_sym
                        const char* pg = strstr(avma, "(pg");
                        snprintf(key, sizeof(key), "%c\t%s\t%s\t%s\t%s",
                                 misc, cat, sec, pg ? pg : avma, isym);
                        SiteCount* sc = get_site(&var_sites[p], key);
                        sc->count_all += 1;
                        if (lk == 'F') sc->count_F_target += 1;
                        else if (lk == 'B') sc->count_B_target += 1;
                        else if (lk == 'L') sc->count_L_target += 1;
                    }
                }
            }
            if (cur_rnd >= 0)
            {
                if (ref_fixed_n[p] == 0)
                {
                    ref_fixed_n[p] = cur_n;
                    memcpy(ref_fixed[p], cur_seq, (size_t)cur_n * sizeof(FixedEvent));
                    fixed_exact_matches[p] += 1;
                }
                else
                {
                    int ok = (cur_n == ref_fixed_n[p]);
                    for (int i = 0; ok && i < cur_n; i += 1)
                    {
                        if (cur_seq[i].misc != ref_fixed[p][i].misc ||
                            cur_seq[i].addr != ref_fixed[p][i].addr ||
                            cur_seq[i].ip != ref_fixed[p][i].ip ||
                            strcmp(cur_seq[i].sec, ref_fixed[p][i].sec) != 0)
                        {
                            ok = 0;
                        }
                    }
                    if (ok) fixed_exact_matches[p] += 1;
                    else fixed_mismatches[p] += 1;
                }
            }
            fclose(ft);
        }
    }

    // 6. Emit output tables
    // 6a. summary.tsv (per pad x list_kind)
    snprintf(path, sizeof(path), "%s/summary.tsv", out_dir);
    FILE* fsum = must_open(path, "w");
    fprintf(fsum, "pad\tlist\tpos\trounds\twait4_min\twait4_med\twait4_max\twait4_mean\tperf_mean\tdelta_min\tdelta_max\tpre_min\tpre_max\tfixed_n\tfixed_text\tfixed_ro\tfixed_bss\tvar_min\tvar_med\tvar_max\tvar_mean\tself_minflt_mean\n");
    for (int p = 0; p < 3; p += 1)
    {
        for (int k = 0; k < 3; k += 1)
        {
            long warr[MAX_ROUNDS], varr[MAX_ROUNDS];
            long wmin = 1000000, wmax = -1, dmin = 1000000, dmax = -1;
            long premin = 1000000, premax = -1, vmin = 1000000, vmax = -1;
            double wsum = 0, psum = 0, vsum = 0;
            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                const TargetCell* tc = &targets[p][r][k];
                if (!tc->seen) die("missing target cell", "-");
                warr[r] = tc->wait4;
                long var_n = tc->var_stack_u + tc->var_stack_k + tc->var_other;
                varr[r] = var_n;
                if (tc->wait4 < wmin) wmin = tc->wait4;
                if (tc->wait4 > wmax) wmax = tc->wait4;
                if (tc->delta < dmin) dmin = tc->delta;
                if (tc->delta > dmax) dmax = tc->delta;
                if (tc->pre_total < premin) premin = tc->pre_total;
                if (tc->pre_total > premax) premax = tc->pre_total;
                if (var_n < vmin) vmin = var_n;
                if (var_n > vmax) vmax = var_n;
                wsum += (double)tc->wait4;
                psum += (double)tc->perf_total;
                vsum += (double)var_n;
            }
            const TargetCell* t0 = &targets[p][0][k];
            long fn = t0->fixed_text + t0->fixed_ro + t0->fixed_bss + t0->fixed_other;
            fprintf(fsum, "%d\t%c\t%d\t%d\t%ld\t%.1f\t%ld\t%.4f\t%.4f\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%.1f\t%ld\t%.4f\t%.3f\n",
                    pads[p], kinds[k], t0->child_idx, MAX_ROUNDS,
                    wmin, median_of(warr, MAX_ROUNDS), wmax, wsum / MAX_ROUNDS,
                    psum / MAX_ROUNDS, dmin, dmax, premin, premax,
                    fn, t0->fixed_text, t0->fixed_ro, t0->fixed_bss,
                    vmin, median_of(varr, MAX_ROUNDS), vmax, vsum / MAX_ROUNDS,
                    (double)self_min_sum[p][k] / (double)self_min_n[p][k]);
        }
    }
    fclose(fsum);

    // 6b. contrasts.tsv (matched-round paired F-B, B-L, F-L on wait4, pre_exec, post_fixed, post_var, delta)
    snprintf(path, sizeof(path), "%s/contrasts.tsv", out_dir);
    FILE* fcon = must_open(path, "w");
    fprintf(fcon, "pad\tcontrast\tmetric\trounds\tmin\tmedian\tmax\tmean\tneg\ttied\tpos\texact_sign_p\n");
    static const int pairs[3][2] = { { 0, 1 }, { 1, 2 }, { 0, 2 } };
    static const char* const pnames[3] = { "F-B", "B-L", "F-L" };
    static const char* const mnames[5] = { "wait4_minflt", "pre_exec", "post_fixed", "post_variable", "wait4_minus_perf" };
    for (int p = 0; p < 3; p += 1)
    {
        for (int c = 0; c < 3; c += 1)
        {
            int a = pairs[c][0];
            int b = pairs[c][1];
            for (int m = 0; m < 5; m += 1)
            {
                long diffs[MAX_ROUNDS];
                long dmin = 1000000, dmax = -1000000;
                double dsum = 0.0;
                int neg = 0, tied = 0, pos = 0;
                for (int r = 0; r < MAX_ROUNDS; r += 1)
                {
                    const TargetCell* ta = &targets[p][r][a];
                    const TargetCell* tb = &targets[p][r][b];
                    long va = 0, vb = 0;
                    if (m == 0) { va = ta->wait4; vb = tb->wait4; }
                    else if (m == 1) { va = ta->pre_total; vb = tb->pre_total; }
                    else if (m == 2)
                    {
                        va = ta->fixed_text + ta->fixed_ro + ta->fixed_bss + ta->fixed_other;
                        vb = tb->fixed_text + tb->fixed_ro + tb->fixed_bss + tb->fixed_other;
                    }
                    else if (m == 3)
                    {
                        va = ta->var_stack_u + ta->var_stack_k + ta->var_other;
                        vb = tb->var_stack_u + tb->var_stack_k + tb->var_other;
                    }
                    else { va = ta->delta; vb = tb->delta; }
                    long d = va - vb;
                    diffs[r] = d;
                    if (d < dmin) dmin = d;
                    if (d > dmax) dmax = d;
                    dsum += (double)d;
                    if (d < 0) neg += 1;
                    else if (d > 0) pos += 1;
                    else tied += 1;
                }
                fprintf(fcon, "%d\t%s\t%s\t%d\t%ld\t%.1f\t%ld\t%.4f\t%d\t%d\t%d\t%.6e\n",
                        pads[p], pnames[c], mnames[m], MAX_ROUNDS,
                        dmin, median_of(diffs, MAX_ROUNDS), dmax, dsum / MAX_ROUNDS,
                        neg, tied, pos, exact_two_sided_sign_p(neg, pos));
            }
        }
    }
    fclose(fcon);

    // 6c. preexec-sites.tsv
    snprintf(path, sizeof(path), "%s/preexec-sites.tsv", out_dir);
    FILE* fpre = must_open(path, "w");
    fprintf(fpre, "misc\taddr_vma\tip_vma\tip_sym\tall_5472\tpos1_216\tpos2_216\tpos3p_5040\tF_target_72\tB_target_72\tL_target_72\n");
    for (int i = 0; i < pre_sites.count; i += 1)
    {
        const SiteCount* sc = &pre_sites.rows[i];
        fprintf(fpre, "%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
                sc->key, sc->count_all, sc->count_pos1, sc->count_pos2, sc->count_pos3p,
                sc->count_F_target, sc->count_B_target, sc->count_L_target);
    }
    fclose(fpre);

    // 6d. fixed-sites.tsv (canonical per-pad ordered fixed post-exec fault map)
    snprintf(path, sizeof(path), "%s/fixed-sites.tsv", out_dir);
    FILE* ffix = must_open(path, "w");
    fprintf(ffix, "pad\tseq\tmisc\tcategory\tsection\taddr\tpage\twindow\tip\tip_sym\n");
    for (int p = 0; p < 3; p += 1)
    {
        for (int i = 0; i < ref_fixed_n[p]; i += 1)
        {
            const FixedEvent* fe = &ref_fixed[p][i];
            fprintf(ffix, "%d\t%d\t%c\t%s\t%s\t%" PRIx64 "\t%" PRIx64 "\t%" PRIx64 "\t%" PRIx64 "\t%s\n",
                    pads[p], i + 1, fe->misc, fe->cat, fe->sec, fe->addr,
                    fe->addr & ~UINT64_C(4095), fe->addr & ~UINT64_C(65535), fe->ip, fe->sym);
        }
    }
    fclose(ffix);

    // 6e. variable-sites.tsv
    snprintf(path, sizeof(path), "%s/variable-sites.tsv", out_dir);
    FILE* fvar = must_open(path, "w");
    fprintf(fvar, "pad\tmisc\tcategory\tsection\tstack_page\tip_sym\ttotal_72\tF_24\tB_24\tL_24\n");
    for (int p = 0; p < 3; p += 1)
    {
        for (int i = 0; i < var_sites[p].count; i += 1)
        {
            const SiteCount* sc = &var_sites[p].rows[i];
            fprintf(fvar, "%d\t%s\t%d\t%d\t%d\t%d\n",
                    pads[p], sc->key, sc->count_all, sc->count_F_target, sc->count_B_target, sc->count_L_target);
        }
    }
    fclose(fvar);

    // 6f. reconciliation.tsv & fillers-check.tsv
    snprintf(path, sizeof(path), "%s/reconciliation.tsv", out_dir);
    FILE* frec = must_open(path, "w");
    fprintf(frec, "check\tnumerator\tdenominator\tnotes\n");
    fprintf(frec, "runs_verified\t%d\t216\t3 pads x 24 rounds x 3 lists\n", nruns);
    fprintf(frec, "perf_lost_events\t%ld\t0\tPERF_RECORD_LOST across all 216 runs\n", total_lost);
    fprintf(frec, "perf_lost_samples\t%ld\t0\tPERF_RECORD_LOST_SAMPLES across all 216 runs\n", total_lost_samples);
    fprintf(frec, "children_total\t%d\t5472\t24*3*(23+25+28) targets + fillers\n", total_children);
    fprintf(frec, "wait4_minus_perf_eq_1\t%d\t%d\tone extra task charge outside perf (other=%d)\n", delta_eq_1, total_children, delta_other);
    fprintf(frec, "pos1_all_pre_eq_2\t%d\t%d\tpos1 targets+fillers pre_exec==2 (other=%d)\n", pos1_pre2, pos1_total, pos1_pre_other);
    fprintf(frec, "pos2_all_pre_eq_1\t%d\t%d\tpos2 targets+fillers pre_exec==1 (other=%d)\n", pos2_pre1, pos2_total, pos2_pre_other);
    fprintf(frec, "pos3p_all_pre_eq_1\t%d\t%d\tpos>=3 targets+fillers pre_exec==1 (other=%d)\n", pos3p_pre1, pos3p_total, pos3p_pre_other);
    fprintf(frec, "fillers_pos1_pre_eq_2\t%d\t%d\tfillers at pos 1 in B and L\n", filler_pos1_pre2, filler_pos1_total);
    fprintf(frec, "fillers_pos2_pre_eq_1\t%d\t%d\tfillers at pos 2 in F and L\n", filler_pos2_pre1, filler_pos2_total);
    fprintf(frec, "fillers_pos3p_pre_eq_1\t%d\t%d\tfillers at pos >= 3\n", filler_pos3p_pre1, filler_pos3p_total);
    fprintf(frec, "launcher_pre_fork_hit_libc_0e0000\t%d\t%d\t0x0e0000..0x0effff window containing execve+0x0\n", lw_hit_0e, n_lw);
    fprintf(frec, "launcher_pre_fork_hit_libc_100000\t%d\t%d\t0x100000..0x10ffff window containing posix_spawn\n", lw_hit_10, n_lw);
    fprintf(frec, "launcher_pre_fork_hit_libc_110000\t%d\t%d\t0x110000..0x11ffff window containing open/dup2\n", lw_hit_11, n_lw);
    fprintf(frec, "launcher_pre_fork_hit_libc_120000\t%d\t%d\t0x120000..0x12ffff window containing clone3 trampoline\n", lw_hit_12, n_lw);
    for (int p = 0; p < 3; p += 1)
    {
        fprintf(frec, "target_fixed_exact_match_p%d\t%d\t72\tidentical ordered fixed sequence of %d sites (mismatches=%d)\n",
                pads[p], fixed_exact_matches[p], ref_fixed_n[p], fixed_mismatches[p]);
    }
    fclose(frec);

    // 6g. balance-strata.tsv (F-B and B-L mean wait4 and exact pre_exec diff by order and copy_idx)
    snprintf(path, sizeof(path), "%s/balance-strata.tsv", out_dir);
    FILE* fstr = must_open(path, "w");
    fprintf(fstr, "pad\tfactor\tlevel\trounds\tmean_F_minus_B_wait4\tmean_B_minus_L_wait4\tmean_F_minus_B_pre\tmean_B_minus_L_pre\n");
    for (int p = 0; p < 3; p += 1)
    {
        for (int o = 0; o < 6; o += 1)
        {
            int n = 0;
            double fb_w = 0, bl_w = 0, fb_p = 0, bl_p = 0;
            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                if (strcmp(targets[p][r][0].order, orders[o]) == 0)
                {
                    fb_w += (double)(targets[p][r][0].wait4 - targets[p][r][1].wait4);
                    bl_w += (double)(targets[p][r][1].wait4 - targets[p][r][2].wait4);
                    fb_p += (double)(targets[p][r][0].pre_total - targets[p][r][1].pre_total);
                    bl_p += (double)(targets[p][r][1].pre_total - targets[p][r][2].pre_total);
                    n += 1;
                }
            }
            fprintf(fstr, "%d\torder\t%s\t%d\t%.3f\t%.3f\t%.3f\t%.3f\n",
                    pads[p], orders[o], n, fb_w / n, bl_w / n, fb_p / n, bl_p / n);
        }
        for (int c = 0; c < 4; c += 1)
        {
            int n = 0;
            double fb_w = 0, bl_w = 0, fb_p = 0, bl_p = 0;
            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                if (targets[p][r][0].copy_idx == c)
                {
                    fb_w += (double)(targets[p][r][0].wait4 - targets[p][r][1].wait4);
                    bl_w += (double)(targets[p][r][1].wait4 - targets[p][r][2].wait4);
                    fb_p += (double)(targets[p][r][0].pre_total - targets[p][r][1].pre_total);
                    bl_p += (double)(targets[p][r][1].pre_total - targets[p][r][2].pre_total);
                    n += 1;
                }
            }
            fprintf(fstr, "%d\tcopy\ta00c%02d\t%d\t%.3f\t%.3f\t%.3f\t%.3f\n",
                    pads[p], c, n, fb_w / n, bl_w / n, fb_p / n, bl_p / n);
        }
    }
    fclose(fstr);

    printf("ANALYZE_OK runs=%d children=%d delta1=%d/%d pos1_pre2=%d/%d pos2_pre1=%d/%d pos3p_pre1=%d/%d\n",
           nruns, total_children, delta_eq_1, total_children,
           pos1_pre2, pos1_total, pos2_pre1, pos2_total, pos3p_pre1, pos3p_total);
    return 0;
}
