// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone C17 offline dispute analyzer for Buster #7187:
//   t6s vs t6p (-O0) on 00068.c pad 0 (pos 4/23) and 00181.c pad 1056 (pos 21/29).
// Reconciles perf samples to wait4, checks ordered fixed fault sets per copy
// and per arm, aligns t6s vs t6p fixed compiler faults (IDENTICAL_ABS /
// MOVED_SAME_REL / MOVED_DIFF_REL / EXTRA_IN_T6S / EXTRA_IN_T6P) by symbol/page
// and read-vs-fetch, and summarizes matched-round contrasts under both the
// original median rule and the 17d835408a offline mean rule (diagnostic only).
#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_LINE = 4096,
    MAX_PATH_LEN = 512,
    MAX_CASES = 2,
    MAX_ARMS = 2,
    MAX_COPIES = 4,
    MAX_ROUNDS = 28,
    MAX_FIXED_SEQ = 160,
    MAX_SITES = 512,
};

static const int CASE_PADS[MAX_CASES] = { 0, 1056 };
static const int CASE_LEN[MAX_CASES] = { 23, 29 };
static const int CASE_POS[MAX_CASES] = { 4, 21 };
static const char* const CASE_FILE[MAX_CASES] = { "00068.c", "00181.c" };
static const char* const ARM_NAMES[MAX_ARMS] = { "t6p", "t6s" };

typedef struct TargetCell TargetCell;
struct TargetCell
{
    int seen;
    int wave;
    int copy_idx;
    int pair_pos;
    int child_idx;
    char rel_order[8];
    long wait4;
    long perf_total;
    long delta;
    long long obj_bytes;
    long pre_total;
    long pre_user;
    long pre_kernel;
    long post_total;
    long post_user;
    long post_kernel;
    long fixed_text;
    long fixed_ro;
    long fixed_data;
    long fixed_bss;
    long fixed_other;
    long var_stack_u;
    long var_stack_k;
    long var_other;
};

typedef struct FixedEvent FixedEvent;
struct FixedEvent
{
    char misc;
    char access_kind[24];
    char cat[32];
    char sec[48];
    uint64_t addr;
    uint64_t page;
    uint64_t window;
    uint64_t sec_off;
    char addr_sym[384];
    uint64_t ip;
    char ip_sym[384];
};

typedef struct FixedSeq FixedSeq;
struct FixedSeq
{
    int seen;
    int n;
    FixedEvent ev[MAX_FIXED_SEQ];
};

typedef struct SiteRow SiteRow;
struct SiteRow
{
    char key[1024];
    int all;
    int pos1;
    int pos2p;
    int t6p_target;
    int t6s_target;
};

typedef struct SiteTable SiteTable;
struct SiteTable
{
    int count;
    SiteRow rows[MAX_SITES];
};

static void die(const char* msg, const char* ctx)
{
    fprintf(stderr, "analyze_disputes error: %s (%s)\n", msg, ctx ? ctx : "-");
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

static int case_idx_of(int pad)
{
    int res = -1;
    if (pad == 0)
    {
        res = 0;
    }
    else if (pad == 1056)
    {
        res = 1;
    }
    return res;
}

static int arm_idx_of(const char* name)
{
    int res = -1;
    if (strcmp(name, "t6p") == 0)
    {
        res = 0;
    }
    else if (strcmp(name, "t6s") == 0)
    {
        res = 1;
    }
    return res;
}

static int cmp_long(const void* a, const void* b)
{
    long va = *(const long*)a;
    long vb = *(const long*)b;
    return (va > vb) - (va < vb);
}

static int cmp_u64(const void* a, const void* b)
{
    uint64_t va = *(const uint64_t*)a;
    uint64_t vb = *(const uint64_t*)b;
    return (va > vb) - (va < vb);
}

static long median2_of(const long* arr, int n)
{
    long tmp[MAX_ROUNDS];
    if (n <= 0 || n > MAX_ROUNDS)
    {
        die("bad median count", "-");
    }
    memcpy(tmp, arr, (size_t)n * sizeof(long));
    qsort(tmp, (size_t)n, sizeof(long), cmp_long);
    long res = 0;
    if (n % 2 == 1)
    {
        res = 2 * tmp[n / 2];
    }
    else
    {
        res = tmp[n / 2 - 1] + tmp[n / 2];
    }
    return res;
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

static SiteRow* get_site(SiteTable* st, const char* key)
{
    SiteRow* res = NULL;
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

static int fixed_event_exact_eq(const FixedEvent* a, const FixedEvent* b)
{
    return a->misc == b->misc &&
           a->addr == b->addr &&
           a->ip == b->ip &&
           strcmp(a->access_kind, b->access_kind) == 0 &&
           strcmp(a->cat, b->cat) == 0 &&
           strcmp(a->sec, b->sec) == 0 &&
           strcmp(a->addr_sym, b->addr_sym) == 0 &&
           strcmp(a->ip_sym, b->ip_sym) == 0;
}

static int fixed_seq_exact_eq(const FixedSeq* a, const FixedSeq* b)
{
    int ok = (a->n == b->n);
    for (int i = 0; ok && i < a->n; i += 1)
    {
        if (!fixed_event_exact_eq(&a->ev[i], &b->ev[i]))
        {
            ok = 0;
        }
    }
    return ok;
}

static int unique_pages(const FixedSeq* s, uint64_t out[MAX_FIXED_SEQ])
{
    uint64_t tmp[MAX_FIXED_SEQ];
    for (int i = 0; i < s->n; i += 1)
    {
        tmp[i] = s->ev[i].page;
    }
    qsort(tmp, (size_t)s->n, sizeof(uint64_t), cmp_u64);
    int u = 0;
    for (int i = 0; i < s->n; i += 1)
    {
        if (u == 0 || tmp[i] != out[u - 1])
        {
            out[u] = tmp[i];
            u += 1;
        }
    }
    return u;
}

static int fixed_seq_pages_eq(const FixedSeq* a, const FixedSeq* b)
{
    uint64_t pa[MAX_FIXED_SEQ];
    uint64_t pb[MAX_FIXED_SEQ];
    int na = unique_pages(a, pa);
    int nb = unique_pages(b, pb);
    int ok = (na == nb);
    for (int i = 0; ok && i < na; i += 1)
    {
        if (pa[i] != pb[i])
        {
            ok = 0;
        }
    }
    return ok;
}

static void strip_sym_off(const char* sym, char* out, size_t cap)
{
    const char* p = strstr(sym, "+0x");
    size_t len = p ? (size_t)(p - sym) : strlen(sym);
    if (len >= cap)
    {
        len = cap - 1;
    }
    memcpy(out, sym, len);
    out[len] = '\0';
}

// Match criterion for aligning canonical t6p vs t6s fixed events
static int fixed_event_logical_match(const FixedEvent* p, const FixedEvent* s)
{
    int match = 0;
    if (p->misc == s->misc &&
        strcmp(p->access_kind, s->access_kind) == 0 &&
        strcmp(p->cat, s->cat) == 0 &&
        strcmp(p->sec, s->sec) == 0)
    {
        if (strcmp(p->addr_sym, s->addr_sym) == 0 && strcmp(p->ip_sym, s->ip_sym) == 0)
        {
            match = 2; // exact symbol+offset match on both addr and ip
        }
        else
        {
            char pa[384], sa[384], pi[384], si[384];
            strip_sym_off(p->addr_sym, pa, sizeof(pa));
            strip_sym_off(s->addr_sym, sa, sizeof(sa));
            strip_sym_off(p->ip_sym, pi, sizeof(pi));
            strip_sym_off(s->ip_sym, si, sizeof(si));
            if (strcmp(pa, sa) == 0 && strcmp(pi, si) == 0)
            {
                match = 1; // same symbol names, offset inside symbol shifted
            }
        }
    }
    return match;
}

static void verify_lists(const char* lists_dir, const char* pins_dir)
{
    char focus_path[MAX_PATH_LEN];
    snprintf(focus_path, sizeof(focus_path), "%s/focus-disputed.tsv", pins_dir);

    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        char expected[40][32];
        int nexp = 0;
        FILE* ff = must_open(focus_path, "r");
        char line[MAX_LINE];
        if (!fgets(line, sizeof(line), ff))
        {
            die("empty focus-disputed.tsv", focus_path);
        }
        while (fgets(line, sizeof(line), ff))
        {
            int lvl = -1, pad = -1, pr = 0, cd = 0;
            char fn[32];
            if (sscanf(line, "%d\t%d\t%31s\t%d\t%d", &lvl, &pad, fn, &pr, &cd) != 5)
            {
                die("bad focus-disputed row", line);
            }
            if (lvl == 0 && pad == CASE_PADS[ci])
            {
                snprintf(expected[nexp], sizeof(expected[nexp]), "%s", fn);
                nexp += 1;
            }
        }
        fclose(ff);
        if (nexp != CASE_LEN[ci])
        {
            die("focus count mismatch", focus_path);
        }

        char lpath[MAX_PATH_LEN];
        snprintf(lpath, sizeof(lpath), "%s/f0-%d", lists_dir, CASE_PADS[ci]);
        FILE* fl = must_open(lpath, "r");
        char prev[MAX_LINE] = { 0 };
        int n = 0;
        while (fgets(line, sizeof(line), fl))
        {
            size_t len = strlen(line);
            while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            {
                line[--len] = '\0';
            }
            if (len != 108)
            {
                die("list line != 108 bytes", lpath);
            }
            if (n > 0 && strcmp(prev, line) >= 0)
            {
                die("list not strictly sorted", lpath);
            }
            snprintf(prev, sizeof(prev), "%s", line);
            const char* sl = strrchr(line, '/');
            if (!sl || n >= nexp || strcmp(sl + 1, expected[n]) != 0)
            {
                die("list entry differs from focus-disputed.tsv", line);
            }
            n += 1;
        }
        fclose(fl);
        if (n != CASE_LEN[ci] || strcmp(expected[CASE_POS[ci] - 1], CASE_FILE[ci]) != 0)
        {
            die("list length or target position mismatch", lpath);
        }
    }
}

static long cell_metric(const TargetCell* tc, int m)
{
    long v = 0;
    if (m == 0) v = tc->wait4;
    else if (m == 1) v = tc->pre_total;
    else if (m == 2) v = tc->delta;
    else if (m == 3) v = tc->fixed_text + tc->fixed_ro + tc->fixed_data + tc->fixed_bss + tc->fixed_other;
    else if (m == 4) v = tc->fixed_text;
    else if (m == 5) v = tc->fixed_ro;
    else if (m == 6) v = tc->fixed_data;
    else if (m == 7) v = tc->fixed_bss;
    else if (m == 8) v = tc->var_stack_u + tc->var_stack_k;
    else if (m == 9) v = tc->var_other;
    return v;
}

static void align_and_emit_diff(FILE* fdiff, FILE* fpsum, int pad, const char* tfile,
                                const FixedSeq* sp, const FixedSeq* ss)
{
    static int dp[MAX_FIXED_SEQ + 1][MAX_FIXED_SEQ + 1];
    int np = sp->n;
    int ns = ss->n;

    for (int i = np; i >= 0; i -= 1)
    {
        for (int j = ns; j >= 0; j -= 1)
        {
            if (i == np || j == ns)
            {
                dp[i][j] = 0;
            }
            else
            {
                int w = fixed_event_logical_match(&sp->ev[i], &ss->ev[j]);
                int best = dp[i + 1][j];
                if (dp[i][j + 1] > best)
                {
                    best = dp[i][j + 1];
                }
                if (w > 0 && dp[i + 1][j + 1] + w > best)
                {
                    best = dp[i + 1][j + 1] + w;
                }
                dp[i][j] = best;
            }
        }
    }

    int cnt_ident = 0;
    int cnt_moved_same = 0;
    int cnt_moved_diff = 0;
    int cnt_extra_s = 0;
    int cnt_extra_p = 0;

    int i = 0;
    int j = 0;
    int row = 0;
    while (i < np || j < ns)
    {
        row += 1;
        int w = (i < np && j < ns) ? fixed_event_logical_match(&sp->ev[i], &ss->ev[j]) : 0;
        if (w > 0 && dp[i][j] == dp[i + 1][j + 1] + w)
        {
            const FixedEvent* ep = &sp->ev[i];
            const FixedEvent* es = &ss->ev[j];
            const char* cls = "IDENTICAL_ABS";
            if (ep->addr == es->addr)
            {
                cls = "IDENTICAL_ABS";
                cnt_ident += 1;
            }
            else if (ep->sec_off == es->sec_off && strcmp(ep->addr_sym, es->addr_sym) == 0)
            {
                cls = "MOVED_SAME_REL";
                cnt_moved_same += 1;
            }
            else
            {
                cls = "MOVED_DIFF_REL";
                cnt_moved_diff += 1;
            }
            int64_t adelta = (int64_t)es->addr - (int64_t)ep->addr;
            int64_t pdelta = ((int64_t)es->page - (int64_t)ep->page) / 4096;
            int64_t wdelta = ((int64_t)es->window - (int64_t)ep->window) / 65536;
            fprintf(fdiff, "%d\t%s\t%d\t%s\t%d\t%d\t%c\t%s\t%s\t%" PRIx64 "\t%" PRIx64 "\t%" PRIx64 "\t%" PRIx64 "\t%" PRId64 "\t%" PRId64 "\t%" PRId64 "\t%s\t%s\t%s\t%s\n",
                    pad, tfile, row, cls, i + 1, j + 1, ep->misc, ep->access_kind, ep->sec,
                    ep->addr, es->addr, ep->sec_off, es->sec_off,
                    adelta, pdelta, wdelta,
                    ep->addr_sym, es->addr_sym, ep->ip_sym, es->ip_sym);
            i += 1;
            j += 1;
        }
        else if (i < np && (j == ns || dp[i + 1][j] >= dp[i][j + 1]))
        {
            const FixedEvent* ep = &sp->ev[i];
            cnt_extra_p += 1;
            fprintf(fdiff, "%d\t%s\t%d\tEXTRA_IN_T6P\t%d\t-\t%c\t%s\t%s\t%" PRIx64 "\t-\t%" PRIx64 "\t-\t-\t-\t-\t%s\t-\t%s\t-\n",
                    pad, tfile, row, i + 1, ep->misc, ep->access_kind, ep->sec,
                    ep->addr, ep->sec_off, ep->addr_sym, ep->ip_sym);
            i += 1;
        }
        else
        {
            const FixedEvent* es = &ss->ev[j];
            cnt_extra_s += 1;
            fprintf(fdiff, "%d\t%s\t%d\tEXTRA_IN_T6S\t-\t%d\t%c\t%s\t%s\t-\t%" PRIx64 "\t-\t%" PRIx64 "\t-\t-\t-\t-\t%s\t-\t%s\n",
                    pad, tfile, row, j + 1, es->misc, es->access_kind, es->sec,
                    es->addr, es->sec_off, es->addr_sym, es->ip_sym);
            j += 1;
        }
    }

    fprintf(fpsum, "%d\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
            pad, tfile, np, ns, ns - np,
            cnt_ident, cnt_moved_same, cnt_moved_diff, cnt_extra_s, cnt_extra_p);
}

int main(int argc, char** argv)
{
    if (argc != 6)
    {
        fprintf(stderr, "usage: analyze_disputes RECORDS_DIR LISTS_DIR ELF_DIR PINS_DIR OUT_TABLES_DIR\n");
        return 2;
    }
    const char* rec_dir = argv[1];
    const char* lists_dir = argv[2];
    (void)argv[3];
    const char* pins_dir = argv[4];
    const char* out_dir = argv[5];

    verify_lists(lists_dir, pins_dir);

    char path[MAX_PATH_LEN];
    char line[MAX_LINE];

    // 1. Verify runs.tsv (112 runs = 2 cases x 28 rounds x 2 arms)
    snprintf(path, sizeof(path), "%s/runs.tsv", rec_dir);
    FILE* fr = must_open(path, "r");
    if (!fgets(line, sizeof(line), fr))
    {
        die("empty runs.tsv", path);
    }
    int nruns = 0;
    int bal_copy[MAX_CASES][MAX_ARMS][MAX_COPIES];
    int bal_rel[MAX_CASES][MAX_ARMS][2]; // 0 = PS, 1 = SP
    unsigned long long slot_ino[MAX_CASES][MAX_ARMS][MAX_COPIES];
    long self_sum[MAX_CASES][MAX_ARMS];
    int self_n[MAX_CASES][MAX_ARMS];
    memset(bal_copy, 0, sizeof(bal_copy));
    memset(bal_rel, 0, sizeof(bal_rel));
    memset(slot_ino, 0, sizeof(slot_ino));
    memset(self_sum, 0, sizeof(self_sum));
    memset(self_n, 0, sizeof(self_n));
    long total_lost = 0;
    long total_lost_samples = 0;

    while (fgets(line, sizeof(line), fr))
    {
        char blk[32], rel[8], aname[8], cname[16], tfile[32], lsha[80];
        int pad = 0, wave = 0, rnd = 0, cyc = 0, row = 0, rot = 0, ppos = 0, cidx = 0;
        int cnt = 0, tidx = 0, lpid = 0, nf = 0, ne = 0, nx = 0;
        unsigned long long cino = 0;
        long smin = 0, smaj = 0, cmin = 0, cmaj = 0, pl = 0, pls = 0, ps = 0;
        if (sscanf(line, "%31s %d %d %d %d %d %d %7s %d %7s %d %15s %llu %d %d %31s %79s %d %ld %ld %ld %ld %ld %ld %d %d %d %ld",
                   blk, &pad, &wave, &rnd, &cyc, &row, &rot, rel, &ppos, aname, &cidx, cname, &cino,
                   &cnt, &tidx, tfile, lsha, &lpid,
                   &smin, &smaj, &cmin, &cmaj, &pl, &pls, &nf, &ne, &nx, &ps) != 28)
        {
            die("bad runs.tsv line", line);
        }
        int ci = case_idx_of(pad);
        int ai = arm_idx_of(aname);
        if (ci < 0 || ai < 0 || rnd < 0 || rnd >= MAX_ROUNDS || cidx < 0 || cidx >= MAX_COPIES ||
            ppos < 0 || ppos > 1 || cnt != CASE_LEN[ci] || tidx != CASE_POS[ci] ||
            strcmp(tfile, CASE_FILE[ci]) != 0 ||
            smaj != 0 || cmaj != 0 || pl != 0 || pls != 0 || nf != cnt || ne != cnt || nx != cnt)
        {
            die("runs.tsv integrity check failed", line);
        }
        total_lost += pl;
        total_lost_samples += pls;
        if (slot_ino[ci][ai][cidx] == 0)
        {
            slot_ino[ci][ai][cidx] = cino;
        }
        else if (slot_ino[ci][ai][cidx] != cino)
        {
            die("copy inode changed across visits", line);
        }
        bal_copy[ci][ai][cidx] += 1;
        bal_rel[ci][ai][strcmp(rel, "PS") == 0 ? 0 : 1] += 1;
        self_sum[ci][ai] += smin;
        self_n[ci][ai] += 1;
        nruns += 1;
    }
    fclose(fr);
    if (nruns != 112)
    {
        die("expected 112 runs", path);
    }
    unsigned long long uniq_inos[MAX_CASES * MAX_ARMS * MAX_COPIES];
    int n_uniq_inos = 0;
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int ai = 0; ai < MAX_ARMS; ai += 1)
        {
            if (bal_rel[ci][ai][0] != 14 || bal_rel[ci][ai][1] != 14)
            {
                die("PS/SP relative order balance != 14/14", "-");
            }
            for (int c = 0; c < MAX_COPIES; c += 1)
            {
                if (bal_copy[ci][ai][c] != 7)
                {
                    die("copy balance != 7 per copy", "-");
                }
                unsigned long long ino = slot_ino[ci][ai][c];
                if (ino == 0)
                {
                    die("zero copy inode", "-");
                }
                for (int u = 0; u < n_uniq_inos; u += 1)
                {
                    if (uniq_inos[u] == ino)
                    {
                        die("reused copy inode across arms/pads/copies", "-");
                    }
                }
                uniq_inos[n_uniq_inos] = ino;
                n_uniq_inos += 1;
            }
        }
    }

    // 2. Parse all 2,912 children
    static TargetCell targets[MAX_CASES][MAX_ROUNDS][MAX_ARMS];
    memset(targets, 0, sizeof(targets));

    int total_children = 0;
    int delta_eq_1 = 0;
    int delta_other = 0;
    int pos1_total = 0, pos1_pre2 = 0, pos1_pre_other = 0;
    int pos2p_total = 0, pos2p_pre1 = 0, pos2p_pre_other = 0;
    int target_pre1 = 0, target_pre_other = 0;

    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        snprintf(path, sizeof(path), "%s/children-p%d.tsv", rec_dir, CASE_PADS[ci]);
        FILE* fc = must_open(path, "r");
        if (!fgets(line, sizeof(line), fc))
        {
            die("empty children file", path);
        }
        int rows_c = 0;
        while (fgets(line, sizeof(line), fc))
        {
            char blk[32], rel[8], aname[8], cname[16], sbase[64];
            int pad = 0, rnd = 0, ppos = 0, cpidx = 0, chidx = 0, is_t = 0, cpid = 0;
            long wmin = 0, wmaj = 0, ptot = 0, delta = 0;
            long long obytes = 0;
            long pre = 0, preU = 0, preK = 0, post = 0, postU = 0, postK = 0;
            long ftxt = 0, fro = 0, fdat = 0, fbss = 0, foth = 0, vsu = 0, vsk = 0, voth = 0;
            if (sscanf(line, "%31s %d %d %7s %d %7s %d %15s %d %d %63s %d %ld %ld %lld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld",
                       blk, &pad, &rnd, rel, &ppos, aname, &cpidx, cname,
                       &chidx, &is_t, sbase, &cpid,
                       &wmin, &wmaj, &obytes, &ptot, &delta,
                       &pre, &preU, &preK, &post, &postU, &postK,
                       &ftxt, &fro, &fdat, &fbss, &foth, &vsu, &vsk, &voth) != 31)
            {
                die("bad children row", line);
            }
            if (pad != CASE_PADS[ci] || wmaj != 0 || obytes <= 0 ||
                pre != preU + preK || post != postU + postK || ptot != pre + post ||
                post != ftxt + fro + fdat + fbss + foth + vsu + vsk + voth ||
                delta != wmin - ptot)
            {
                die("children internal arithmetic mismatch", line);
            }
            total_children += 1;
            rows_c += 1;
            if (delta == 1) delta_eq_1 += 1;
            else delta_other += 1;

            if (chidx == 1)
            {
                pos1_total += 1;
                if (pre == 2) pos1_pre2 += 1;
                else pos1_pre_other += 1;
            }
            else
            {
                pos2p_total += 1;
                if (pre == 1) pos2p_pre1 += 1;
                else pos2p_pre_other += 1;
            }

            if (is_t)
            {
                int ai = arm_idx_of(aname);
                if (ai < 0 || rnd < 0 || rnd >= MAX_ROUNDS)
                {
                    die("bad target index", line);
                }
                TargetCell* tc = &targets[ci][rnd][ai];
                if (tc->seen)
                {
                    die("duplicate target cell", line);
                }
                tc->seen = 1;
                tc->wave = rnd / 4;
                tc->copy_idx = cpidx;
                tc->pair_pos = ppos;
                tc->child_idx = chidx;
                snprintf(tc->rel_order, sizeof(tc->rel_order), "%s", rel);
                tc->wait4 = wmin;
                tc->perf_total = ptot;
                tc->delta = delta;
                tc->obj_bytes = obytes;
                tc->pre_total = pre;
                tc->pre_user = preU;
                tc->pre_kernel = preK;
                tc->post_total = post;
                tc->post_user = postU;
                tc->post_kernel = postK;
                tc->fixed_text = ftxt;
                tc->fixed_ro = fro;
                tc->fixed_data = fdat;
                tc->fixed_bss = fbss;
                tc->fixed_other = foth;
                tc->var_stack_u = vsu;
                tc->var_stack_k = vsk;
                tc->var_other = voth;

                if (pre == 1) target_pre1 += 1;
                else target_pre_other += 1;
            }
        }
        fclose(fc);
        if (rows_c != MAX_ROUNDS * MAX_ARMS * CASE_LEN[ci])
        {
            die("unexpected children row count", path);
        }
    }
    if (total_children != 2912)
    {
        die("total children != 2912", "-");
    }

    int obj_match_rounds = 0;
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int r = 0; r < MAX_ROUNDS; r += 1)
        {
            if (!targets[ci][r][0].seen || !targets[ci][r][1].seen)
            {
                die("missing target pair in round", "-");
            }
            if (targets[ci][r][0].obj_bytes == targets[ci][r][1].obj_bytes)
            {
                obj_match_rounds += 1;
            }
        }
    }

    // 3. Parse all preexec sites across all 2,912 children
    static SiteTable pre_sites;
    memset(&pre_sites, 0, sizeof(pre_sites));
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        snprintf(path, sizeof(path), "%s/preexec-p%d.tsv", rec_dir, CASE_PADS[ci]);
        FILE* fp = must_open(path, "r");
        if (!fgets(line, sizeof(line), fp))
        {
            die("empty preexec file", path);
        }
        while (fgets(line, sizeof(line), fp))
        {
            char blk[32], aname[8], sbase[64], acc[24], avma[192], ivma[192], isym[192];
            char misc = 0;
            int pad = 0, rnd = 0, cpidx = 0, chidx = 0, is_t = 0, cpid = 0, seq = 0;
            uint64_t addr = 0, ip = 0;
            if (sscanf(line, "%31s %d %d %7s %d %d %d %63s %d %d %c %23s %" SCNx64 " %" SCNx64 " %191s %191s %191s",
                       blk, &pad, &rnd, aname, &cpidx, &chidx, &is_t, sbase, &cpid, &seq,
                       &misc, acc, &addr, &ip, avma, ivma, isym) != 17)
            {
                die("bad preexec row", line);
            }
            char key[1024];
            snprintf(key, sizeof(key), "%c\t%s\t%s\t%s\t%s", misc, acc, avma, ivma, isym);
            SiteRow* sr = get_site(&pre_sites, key);
            sr->all += 1;
            if (chidx == 1) sr->pos1 += 1;
            else sr->pos2p += 1;
            if (is_t)
            {
                if (strcmp(aname, "t6p") == 0) sr->t6p_target += 1;
                else sr->t6s_target += 1;
            }
        }
        fclose(fp);
    }

    // 4. Parse ALL target-events: store per-launch fixed sequence (for per-copy and per-arm comparison)
    //    and aggregate variable post-exec sites.
    static FixedSeq target_fixed[MAX_CASES][MAX_ARMS][MAX_ROUNDS];
    memset(target_fixed, 0, sizeof(target_fixed));
    static SiteTable var_sites[MAX_CASES];
    memset(var_sites, 0, sizeof(var_sites));

    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int half = 0; half < 2; half += 1)
        {
            snprintf(path, sizeof(path), "%s/target-events-p%d-w%s.tsv",
                     rec_dir, CASE_PADS[ci], half == 0 ? "03" : "46");
            FILE* ft = must_open(path, "r");
            if (!fgets(line, sizeof(line), ft))
            {
                die("empty target-events file", path);
            }
            while (fgets(line, sizeof(line), ft))
            {
                char blk[32], aname[8], acc[24], cat[32], sec[48];
                char asym[384], idso[128], isym[384], avma[384];
                char phase = 0, misc = 0;
                int pad = 0, rnd = 0, cpidx = 0, chidx = 0, seq = 0;
                uint64_t addr = 0, page = 0, win = 0, soff = 0, ip = 0;
                if (sscanf(line, "%31s %d %d %7s %d %d %d %c %c %23s %31s %47s %" SCNx64 " %" SCNx64 " %" SCNx64 " %" SCNx64 " %383s %" SCNx64 " %127s %383s %383s",
                           blk, &pad, &rnd, aname, &cpidx, &chidx, &seq, &phase, &misc, acc,
                           cat, sec, &addr, &page, &win, &soff, asym, &ip, idso, isym, avma) != 21)
                {
                    die("bad target-events row", line);
                }
                int ai = arm_idx_of(aname);
                if (pad != CASE_PADS[ci] || ai < 0 || rnd < 0 || rnd >= MAX_ROUNDS)
                {
                    die("target-events index out of bounds", line);
                }
                target_fixed[ci][ai][rnd].seen = 1;
                if (phase == 'E')
                {
                    if (strncmp(cat, "fixed_", 6) == 0)
                    {
                        FixedSeq* fs = &target_fixed[ci][ai][rnd];
                        if (fs->n >= MAX_FIXED_SEQ)
                        {
                            die("too many fixed events", path);
                        }
                        FixedEvent* fe = &fs->ev[fs->n];
                        fe->misc = misc;
                        snprintf(fe->access_kind, sizeof(fe->access_kind), "%s", acc);
                        snprintf(fe->cat, sizeof(fe->cat), "%s", cat);
                        snprintf(fe->sec, sizeof(fe->sec), "%s", sec);
                        fe->addr = addr;
                        fe->page = page;
                        fe->window = win;
                        fe->sec_off = soff;
                        snprintf(fe->addr_sym, sizeof(fe->addr_sym), "%s", asym);
                        fe->ip = ip;
                        snprintf(fe->ip_sym, sizeof(fe->ip_sym), "%s", isym);
                        fs->n += 1;
                    }
                    else
                    {
                        char key[1024];
                        snprintf(key, sizeof(key), "%c\t%s\t%s\t%s\t%s\t%s",
                                 misc, acc, cat, sec, asym, isym);
                        SiteRow* sr = get_site(&var_sites[ci], key);
                        sr->all += 1;
                        if (ai == 0) sr->t6p_target += 1;
                        else sr->t6s_target += 1;
                    }
                }
            }
            fclose(ft);
        }
    }

    // 5. Select modal (most frequent) fixed sequence per (case, arm) as canonical,
    //    check ordered fixed-fault consistency per copy (7/7) and per arm (28/28),
    //    and log any divergent launch into fixed-divergences.tsv.
    int canon_round[MAX_CASES][MAX_ARMS] = { { 0 } };
    int arm_seq_match[MAX_CASES][MAX_ARMS] = { { 0 } };
    int arm_page_match[MAX_CASES][MAX_ARMS] = { { 0 } };
    int copy_seq_match[MAX_CASES][MAX_ARMS][MAX_COPIES] = { { { 0 } } };
    int copy_vs_arm_match[MAX_CASES][MAX_ARMS][MAX_COPIES] = { { { 0 } } };
    int copy_page_match[MAX_CASES][MAX_ARMS][MAX_COPIES] = { { { 0 } } };

    snprintf(path, sizeof(path), "%s/fixed-consistency.tsv", out_dir);
    FILE* fcons = must_open(path, "w");
    fprintf(fcons, "pad\ttarget\tarm\tscope\tlaunches\tcanonical_n\texact_seq_matches\tunique_page_matches\tmatches_arm_canonical\n");

    snprintf(path, sizeof(path), "%s/fixed-divergences.tsv", out_dir);
    FILE* fdiv = must_open(path, "w");
    fprintf(fdiv, "pad\ttarget\tarm\tround\tcopy_idx\tcanon_n\tlaunch_n\tpages_match\tfirst_diff_seq\tcanon_site\tlaunch_site\n");

    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int ai = 0; ai < MAX_ARMS; ai += 1)
        {
            int best_r = 0;
            int best_cnt = -1;
            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                if (!target_fixed[ci][ai][r].seen)
                {
                    die("missing round fixed trace", "-");
                }
                int cnt = 0;
                for (int r2 = 0; r2 < MAX_ROUNDS; r2 += 1)
                {
                    if (fixed_seq_exact_eq(&target_fixed[ci][ai][r], &target_fixed[ci][ai][r2]))
                    {
                        cnt += 1;
                    }
                }
                if (cnt > best_cnt)
                {
                    best_cnt = cnt;
                    best_r = r;
                }
            }
            canon_round[ci][ai] = best_r;
            const FixedSeq* arm_ref = &target_fixed[ci][ai][best_r];

            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                const FixedSeq* cur = &target_fixed[ci][ai][r];
                int seq_ok = fixed_seq_exact_eq(cur, arm_ref);
                int pg_ok = fixed_seq_pages_eq(cur, arm_ref);
                if (seq_ok)
                {
                    arm_seq_match[ci][ai] += 1;
                }
                else
                {
                    int kdiff = 0;
                    int lim = (cur->n < arm_ref->n) ? cur->n : arm_ref->n;
                    while (kdiff < lim && fixed_event_exact_eq(&cur->ev[kdiff], &arm_ref->ev[kdiff]))
                    {
                        kdiff += 1;
                    }
                    char cbuf[512] = "-";
                    char lbuf[512] = "-";
                    if (kdiff < arm_ref->n)
                    {
                        snprintf(cbuf, sizeof(cbuf), "%s:%s@%" PRIx64 "(%s)",
                                 arm_ref->ev[kdiff].sec, arm_ref->ev[kdiff].access_kind,
                                 arm_ref->ev[kdiff].addr, arm_ref->ev[kdiff].addr_sym);
                    }
                    if (kdiff < cur->n)
                    {
                        snprintf(lbuf, sizeof(lbuf), "%s:%s@%" PRIx64 "(%s)",
                                 cur->ev[kdiff].sec, cur->ev[kdiff].access_kind,
                                 cur->ev[kdiff].addr, cur->ev[kdiff].addr_sym);
                    }
                    fprintf(fdiv, "%d\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%s\n",
                            CASE_PADS[ci], CASE_FILE[ci], ARM_NAMES[ai],
                            r, targets[ci][r][ai].copy_idx, arm_ref->n, cur->n,
                            pg_ok, kdiff + 1, cbuf, lbuf);
                }
                if (pg_ok)
                {
                    arm_page_match[ci][ai] += 1;
                }
            }
            fprintf(fcons, "%d\t%s\t%s\tall_28\t28\t%d\t%d\t%d\t%d\n",
                    CASE_PADS[ci], CASE_FILE[ci], ARM_NAMES[ai],
                    arm_ref->n, arm_seq_match[ci][ai], arm_page_match[ci][ai], arm_seq_match[ci][ai]);

            for (int c = 0; c < MAX_COPIES; c += 1)
            {
                const FixedSeq* cref = NULL;
                int n_c = 0;
                for (int r = 0; r < MAX_ROUNDS; r += 1)
                {
                    if (targets[ci][r][ai].copy_idx == c)
                    {
                        const FixedSeq* cur = &target_fixed[ci][ai][r];
                        if (!cref) cref = cur;
                        if (fixed_seq_exact_eq(cur, cref)) copy_seq_match[ci][ai][c] += 1;
                        if (fixed_seq_pages_eq(cur, cref)) copy_page_match[ci][ai][c] += 1;
                        if (fixed_seq_exact_eq(cur, arm_ref)) copy_vs_arm_match[ci][ai][c] += 1;
                        n_c += 1;
                    }
                }
                if (n_c != 7 || !cref)
                {
                    die("copy count != 7 in fixed consistency", "-");
                }
                fprintf(fcons, "%d\t%s\t%s\tcopy_%d\t7\t%d\t%d\t%d\t%d\n",
                        CASE_PADS[ci], CASE_FILE[ci], ARM_NAMES[ai], c,
                        cref->n, copy_seq_match[ci][ai][c], copy_page_match[ci][ai][c],
                        copy_vs_arm_match[ci][ai][c]);
            }
        }
    }
    fclose(fcons);
    fclose(fdiv);

    // 6a. summary.tsv (per case x arm)
    snprintf(path, sizeof(path), "%s/summary.tsv", out_dir);
    FILE* fsum = must_open(path, "w");
    fprintf(fsum, "pad\ttarget\tpos\tarm\trounds\twait4_min\twait4_med\twait4_max\twait4_mean\tperf_mean\tdelta_min\tdelta_max\tpre_min\tpre_max\tfixed_min\tfixed_max\tfixed_mean\tfixed_text\tfixed_ro\tfixed_data\tfixed_bss\tfixed_other\tvar_stack_min\tvar_stack_med\tvar_stack_max\tvar_stack_mean\tvar_other_max\tself_minflt_mean\n");
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int ai = 0; ai < MAX_ARMS; ai += 1)
        {
            long warr[MAX_ROUNDS], sarr[MAX_ROUNDS];
            long wmin = 1000000, wmax = -1, dmin = 1000000, dmax = -1;
            long premin = 1000000, premax = -1, fmin = 1000000, fmax = -1;
            long smin = 1000000, smax = -1, omax = -1;
            double wsum = 0, psum = 0, fsum_v = 0, vsum = 0;
            double ftxt = 0, fro = 0, fdat = 0, fbss = 0, foth = 0;
            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                const TargetCell* tc = &targets[ci][r][ai];
                long fn = cell_metric(tc, 3);
                long vs = cell_metric(tc, 8);
                warr[r] = tc->wait4;
                sarr[r] = vs;
                if (tc->wait4 < wmin) wmin = tc->wait4;
                if (tc->wait4 > wmax) wmax = tc->wait4;
                if (tc->delta < dmin) dmin = tc->delta;
                if (tc->delta > dmax) dmax = tc->delta;
                if (tc->pre_total < premin) premin = tc->pre_total;
                if (tc->pre_total > premax) premax = tc->pre_total;
                if (fn < fmin) fmin = fn;
                if (fn > fmax) fmax = fn;
                if (vs < smin) smin = vs;
                if (vs > smax) smax = vs;
                if (tc->var_other > omax) omax = tc->var_other;
                wsum += (double)tc->wait4;
                psum += (double)tc->perf_total;
                fsum_v += (double)fn;
                vsum += (double)vs;
                ftxt += (double)tc->fixed_text;
                fro += (double)tc->fixed_ro;
                fdat += (double)tc->fixed_data;
                fbss += (double)tc->fixed_bss;
                foth += (double)tc->fixed_other;
            }
            fprintf(fsum, "%d\t%s\t%d/%d\t%s\t28\t%ld\t%.1f\t%ld\t%.4f\t%.4f\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%.4f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%ld\t%.1f\t%ld\t%.4f\t%ld\t%.3f\n",
                    CASE_PADS[ci], CASE_FILE[ci], CASE_POS[ci], CASE_LEN[ci], ARM_NAMES[ai],
                    wmin, 0.5 * (double)median2_of(warr, MAX_ROUNDS), wmax, wsum / 28.0,
                    psum / 28.0, dmin, dmax, premin, premax,
                    fmin, fmax, fsum_v / 28.0,
                    ftxt / 28.0, fro / 28.0, fdat / 28.0, fbss / 28.0, foth / 28.0,
                    smin, 0.5 * (double)median2_of(sarr, MAX_ROUNDS), smax, vsum / 28.0, omax,
                    (double)self_sum[ci][ai] / (double)self_n[ci][ai]);
        }
    }
    fclose(fsum);

    // 6b. copy-summary.tsv (per case x arm x copy)
    snprintf(path, sizeof(path), "%s/copy-summary.tsv", out_dir);
    FILE* fcs = must_open(path, "w");
    fprintf(fcs, "pad\ttarget\tarm\tcopy_idx\trounds\twait4_min\twait4_med\twait4_max\twait4_mean\tpre_mean\tfixed_mean\tvar_stack_min\tvar_stack_med\tvar_stack_max\tvar_stack_mean\tvar_other_max\tfixed_seq_7of7\tfixed_vs_arm_7of7\n");
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int ai = 0; ai < MAX_ARMS; ai += 1)
        {
            for (int c = 0; c < MAX_COPIES; c += 1)
            {
                long warr[7], sarr[7];
                long wmin = 1000000, wmax = -1, smin = 1000000, smax = -1, omax = -1;
                double wsum = 0, presum = 0, fsum_v = 0, vsum = 0;
                int k = 0;
                for (int r = 0; r < MAX_ROUNDS; r += 1)
                {
                    const TargetCell* tc = &targets[ci][r][ai];
                    if (tc->copy_idx == c)
                    {
                        long fn = cell_metric(tc, 3);
                        long vs = cell_metric(tc, 8);
                        warr[k] = tc->wait4;
                        sarr[k] = vs;
                        if (tc->wait4 < wmin) wmin = tc->wait4;
                        if (tc->wait4 > wmax) wmax = tc->wait4;
                        if (vs < smin) smin = vs;
                        if (vs > smax) smax = vs;
                        if (tc->var_other > omax) omax = tc->var_other;
                        wsum += (double)tc->wait4;
                        presum += (double)tc->pre_total;
                        fsum_v += (double)fn;
                        vsum += (double)vs;
                        k += 1;
                    }
                }
                fprintf(fcs, "%d\t%s\t%s\t%d\t7\t%ld\t%.1f\t%ld\t%.4f\t%.4f\t%.4f\t%ld\t%.1f\t%ld\t%.4f\t%ld\t%d\t%d\n",
                        CASE_PADS[ci], CASE_FILE[ci], ARM_NAMES[ai], c,
                        wmin, 0.5 * (double)median2_of(warr, 7), wmax, wsum / 7.0,
                        presum / 7.0, fsum_v / 7.0,
                        smin, 0.5 * (double)median2_of(sarr, 7), smax, vsum / 7.0, omax,
                        copy_seq_match[ci][ai][c], copy_vs_arm_match[ci][ai][c]);
            }
        }
    }
    fclose(fcs);

    // 6c. rounds.tsv (all 56 matched rounds decomposed side-by-side)
    snprintf(path, sizeof(path), "%s/rounds.tsv", out_dir);
    FILE* frnd = must_open(path, "w");
    fprintf(frnd, "pad\ttarget\twave\tround\tcopy_idx\trel_order\tt6p_wait4\tt6s_wait4\td_wait4\tt6p_pre\tt6s_pre\td_pre\tt6p_delta\tt6s_delta\td_delta\tt6p_fixed\tt6s_fixed\td_fixed\tt6p_var_stack\tt6s_var_stack\td_var_stack\tt6p_var_other\tt6s_var_other\td_var_other\n");
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int r = 0; r < MAX_ROUNDS; r += 1)
        {
            const TargetCell* tp = &targets[ci][r][0];
            const TargetCell* ts = &targets[ci][r][1];
            long fp = cell_metric(tp, 3);
            long fs = cell_metric(ts, 3);
            long vp = cell_metric(tp, 8);
            long vs = cell_metric(ts, 8);
            fprintf(frnd, "%d\t%s\t%d\t%d\t%d\t%s\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\n",
                    CASE_PADS[ci], CASE_FILE[ci], tp->wave, r, tp->copy_idx, tp->rel_order,
                    tp->wait4, ts->wait4, ts->wait4 - tp->wait4,
                    tp->pre_total, ts->pre_total, ts->pre_total - tp->pre_total,
                    tp->delta, ts->delta, ts->delta - tp->delta,
                    fp, fs, fs - fp,
                    vp, vs, vs - vp,
                    tp->var_other, ts->var_other, ts->var_other - tp->var_other);
        }
    }
    fclose(frnd);

    // 6d. contrasts.tsv (t6s - t6p on every component; median & offline 17d835408a mean rule diagnostic)
    snprintf(path, sizeof(path), "%s/contrasts.tsv", out_dir);
    FILE* fcon = must_open(path, "w");
    fprintf(fcon, "pad\ttarget\tmetric\trounds\tt6p_med\tt6s_med\td_med\tt6p_mean\tt6s_mean\tsum_d\tmean_d\td_min\td_med_paired\td_max\tneg\ttied\tpos\texact_sign_p\told_med_flag\toffline_mean_flag\n");
    static const char* const mnames[10] = {
        "wait4_minflt",
        "pre_exec",
        "wait4_minus_perf",
        "post_fixed",
        "fixed_text",
        "fixed_ro",
        "fixed_data",
        "fixed_bss",
        "post_var_stack",
        "post_var_other",
    };
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int m = 0; m < 10; m += 1)
        {
            long vp[MAX_ROUNDS], vs[MAX_ROUNDS], diffs[MAX_ROUNDS];
            long sp = 0, ss = 0, sd = 0, dmin = 1000000, dmax = -1000000;
            int neg = 0, tied = 0, pos = 0;
            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                vp[r] = cell_metric(&targets[ci][r][0], m);
                vs[r] = cell_metric(&targets[ci][r][1], m);
                long d = vs[r] - vp[r];
                diffs[r] = d;
                sp += vp[r];
                ss += vs[r];
                sd += d;
                if (d < dmin) dmin = d;
                if (d > dmax) dmax = d;
                if (d < 0) neg += 1;
                else if (d > 0) pos += 1;
                else tied += 1;
            }
            long mp2 = median2_of(vp, MAX_ROUNDS);
            long ms2 = median2_of(vs, MAX_ROUNDS);
            long md2 = median2_of(diffs, MAX_ROUNDS);
            fprintf(fcon, "%d\t%s\t%s\t28\t%.1f\t%.1f\t%.1f\t%.4f\t%.4f\t%ld\t%.4f\t%ld\t%.1f\t%ld\t%d\t%d\t%d\t%.6e\t%d\t%d\n",
                    CASE_PADS[ci], CASE_FILE[ci], mnames[m],
                    0.5 * (double)mp2, 0.5 * (double)ms2, 0.5 * (double)(ms2 - mp2),
                    (double)sp / 28.0, (double)ss / 28.0, sd, (double)sd / 28.0,
                    dmin, 0.5 * (double)md2, dmax,
                    neg, tied, pos, exact_two_sided_sign_p(neg, pos),
                    ms2 > mp2 ? 1 : 0, sd >= 15 ? 1 : 0);
        }
    }
    fclose(fcon);

    // 6e. strata.tsv (by rel_order, copy, wave)
    snprintf(path, sizeof(path), "%s/strata.tsv", out_dir);
    FILE* fstr = must_open(path, "w");
    fprintf(fstr, "pad\ttarget\tfactor\tlevel\trounds\tsum_d_wait4\tmean_d_wait4\tsum_d_fixed\tmean_d_fixed\tsum_d_var_stack\tmean_d_var_stack\n");
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int oi = 0; oi < 2; oi += 1)
        {
            const char* want = (oi == 0) ? "PS" : "SP";
            int n = 0;
            long dw = 0, df = 0, dv = 0;
            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                if (strcmp(targets[ci][r][0].rel_order, want) == 0)
                {
                    dw += targets[ci][r][1].wait4 - targets[ci][r][0].wait4;
                    df += cell_metric(&targets[ci][r][1], 3) - cell_metric(&targets[ci][r][0], 3);
                    dv += cell_metric(&targets[ci][r][1], 8) - cell_metric(&targets[ci][r][0], 8);
                    n += 1;
                }
            }
            fprintf(fstr, "%d\t%s\torder\t%s\t%d\t%ld\t%.4f\t%ld\t%.4f\t%ld\t%.4f\n",
                    CASE_PADS[ci], CASE_FILE[ci], want, n, dw, (double)dw / n, df, (double)df / n, dv, (double)dv / n);
        }
        for (int c = 0; c < MAX_COPIES; c += 1)
        {
            int n = 0;
            long dw = 0, df = 0, dv = 0;
            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                if (targets[ci][r][0].copy_idx == c)
                {
                    dw += targets[ci][r][1].wait4 - targets[ci][r][0].wait4;
                    df += cell_metric(&targets[ci][r][1], 3) - cell_metric(&targets[ci][r][0], 3);
                    dv += cell_metric(&targets[ci][r][1], 8) - cell_metric(&targets[ci][r][0], 8);
                    n += 1;
                }
            }
            fprintf(fstr, "%d\t%s\tcopy\tc%d\t%d\t%ld\t%.4f\t%ld\t%.4f\t%ld\t%.4f\n",
                    CASE_PADS[ci], CASE_FILE[ci], c, n, dw, (double)dw / n, df, (double)df / n, dv, (double)dv / n);
        }
        for (int w = 0; w < 7; w += 1)
        {
            int n = 0;
            long dw = 0, df = 0, dv = 0;
            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                if (targets[ci][r][0].wave == w)
                {
                    dw += targets[ci][r][1].wait4 - targets[ci][r][0].wait4;
                    df += cell_metric(&targets[ci][r][1], 3) - cell_metric(&targets[ci][r][0], 3);
                    dv += cell_metric(&targets[ci][r][1], 8) - cell_metric(&targets[ci][r][0], 8);
                    n += 1;
                }
            }
            fprintf(fstr, "%d\t%s\tcycle\tcyc%d\t%d\t%ld\t%.4f\t%ld\t%.4f\t%ld\t%.4f\n",
                    CASE_PADS[ci], CASE_FILE[ci], w, n, dw, (double)dw / n, df, (double)df / n, dv, (double)dv / n);
        }
    }
    fclose(fstr);

    // 6f. preexec-sites.tsv
    snprintf(path, sizeof(path), "%s/preexec-sites.tsv", out_dir);
    FILE* fpre = must_open(path, "w");
    fprintf(fpre, "misc\taccess_kind\taddr_vma\tip_vma\tip_sym\tall_2912\tpos1_112\tpos2p_2800\tt6p_target_56\tt6s_target_56\n");
    for (int i = 0; i < pre_sites.count; i += 1)
    {
        const SiteRow* sr = &pre_sites.rows[i];
        fprintf(fpre, "%s\t%d\t%d\t%d\t%d\t%d\n",
                sr->key, sr->all, sr->pos1, sr->pos2p, sr->t6p_target, sr->t6s_target);
    }
    fclose(fpre);

    // 6g. fixed-sites.tsv, fixed-diff.tsv, fixed-pages-summary.tsv
    snprintf(path, sizeof(path), "%s/fixed-sites.tsv", out_dir);
    FILE* ffix = must_open(path, "w");
    fprintf(ffix, "pad\ttarget\tarm\tseq\tmisc\taccess_kind\tcategory\tsection\taddr\tpage\twindow\tsec_off\taddr_sym\tip\tip_sym\n");
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int ai = 0; ai < MAX_ARMS; ai += 1)
        {
            const FixedSeq* fs = &target_fixed[ci][ai][canon_round[ci][ai]];
            for (int i = 0; i < fs->n; i += 1)
            {
                const FixedEvent* fe = &fs->ev[i];
                fprintf(ffix, "%d\t%s\t%s\t%d\t%c\t%s\t%s\t%s\t%" PRIx64 "\t%" PRIx64 "\t%" PRIx64 "\t%" PRIx64 "\t%s\t%" PRIx64 "\t%s\n",
                        CASE_PADS[ci], CASE_FILE[ci], ARM_NAMES[ai], i + 1,
                        fe->misc, fe->access_kind, fe->cat, fe->sec,
                        fe->addr, fe->page, fe->window, fe->sec_off,
                        fe->addr_sym, fe->ip, fe->ip_sym);
            }
        }
    }
    fclose(ffix);

    snprintf(path, sizeof(path), "%s/fixed-diff.tsv", out_dir);
    FILE* fdiff = must_open(path, "w");
    fprintf(fdiff, "pad\ttarget\talign_row\trelation\tt6p_seq\tt6s_seq\tmisc\taccess_kind\tsection\tt6p_addr\tt6s_addr\tt6p_sec_off\tt6s_sec_off\taddr_delta\tpage_delta\twin_delta\tt6p_addr_sym\tt6s_addr_sym\tt6p_ip_sym\tt6s_ip_sym\n");

    snprintf(path, sizeof(path), "%s/fixed-pages-summary.tsv", out_dir);
    FILE* fpsum = must_open(path, "w");
    fprintf(fpsum, "pad\ttarget\tt6p_fixed_n\tt6s_fixed_n\td_fixed_n\tidentical_abs\tmoved_same_rel\tmoved_diff_rel\textra_in_t6s\textra_in_t6p\n");

    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        align_and_emit_diff(fdiff, fpsum, CASE_PADS[ci], CASE_FILE[ci],
                            &target_fixed[ci][0][canon_round[ci][0]],
                            &target_fixed[ci][1][canon_round[ci][1]]);
    }
    fclose(fdiff);
    fclose(fpsum);

    // 6h. variable-sites.tsv
    snprintf(path, sizeof(path), "%s/variable-sites.tsv", out_dir);
    FILE* fvar = must_open(path, "w");
    fprintf(fvar, "pad\ttarget\tmisc\taccess_kind\tcategory\tsection\tstack_page\tip_sym\ttotal_56\tt6p_28\tt6s_28\tdiff_t6s_minus_t6p\n");
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int i = 0; i < var_sites[ci].count; i += 1)
        {
            const SiteRow* sr = &var_sites[ci].rows[i];
            fprintf(fvar, "%d\t%s\t%s\t%d\t%d\t%d\t%d\n",
                    CASE_PADS[ci], CASE_FILE[ci], sr->key,
                    sr->all, sr->t6p_target, sr->t6s_target,
                    sr->t6s_target - sr->t6p_target);
        }
    }
    fclose(fvar);

    // 6i. reconciliation.tsv
    snprintf(path, sizeof(path), "%s/reconciliation.tsv", out_dir);
    FILE* frec = must_open(path, "w");
    fprintf(frec, "check\tnumerator\tdenominator\tnotes\n");
    fprintf(frec, "runs_verified\t%d\t112\t2 disputed cases x 28 rounds x 2 arms\n", nruns);
    fprintf(frec, "persistent_copy_inodes\t%d\t16\t4 persistent distinct inodes per arm x pad across all 7 visits\n", n_uniq_inos);
    fprintf(frec, "perf_lost_events\t%ld\t0\tPERF_RECORD_LOST across all 112 runs\n", total_lost);
    fprintf(frec, "perf_lost_samples\t%ld\t0\tPERF_RECORD_LOST_SAMPLES across all 112 runs\n", total_lost_samples);
    fprintf(frec, "children_total\t%d\t2912\t56*(23+29) targets + preceding/following entries\n", total_children);
    fprintf(frec, "wait4_minus_perf_eq_1\t%d\t%d\tone unsampled kernel arg-page charge outside perf (other=%d)\n", delta_eq_1, total_children, delta_other);
    fprintf(frec, "pos1_all_pre_eq_2\t%d\t%d\tpos 1 fillers pre_exec==2 (other=%d)\n", pos1_pre2, pos1_total, pos1_pre_other);
    fprintf(frec, "pos2p_all_pre_eq_1\t%d\t%d\tpos >=2 children pre_exec==1 (other=%d)\n", pos2p_pre1, pos2p_total, pos2p_pre_other);
    fprintf(frec, "target_pre_eq_1\t%d\t112\tall target launches (pos 4 and pos 21) pre_exec==1 (other=%d)\n", target_pre1, target_pre_other);
    fprintf(frec, "target_obj_bytes_match\t%d\t56\tidentical target object length between t6p and t6s per round\n", obj_match_rounds);
    for (int ci = 0; ci < MAX_CASES; ci += 1)
    {
        for (int ai = 0; ai < MAX_ARMS; ai += 1)
        {
            fprintf(frec, "fixed_exact_seq_p%d_%s\t%d\t28\tordered fixed sequence of %d sites (pages_match=%d/28)\n",
                    CASE_PADS[ci], ARM_NAMES[ai],
                    arm_seq_match[ci][ai], target_fixed[ci][ai][canon_round[ci][ai]].n, arm_page_match[ci][ai]);
        }
    }
    fclose(frec);

    printf("ANALYZE_DISPUTES_OK runs=%d children=%d delta1=%d/%d obj_match=%d/56\n",
           nruns, total_children, delta_eq_1, total_children, obj_match_rounds);
    return 0;
}
