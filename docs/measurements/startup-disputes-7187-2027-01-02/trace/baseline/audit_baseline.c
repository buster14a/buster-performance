// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone C17 offline baseline auditor for the two disputed -O0 comparisons
// from buster-performance@f9debacd24 (relink-qualification-7187-2027-01-01):
//   1) 00068.c at pad 0 (pos 4 of 23 in f0-0), t6s vs t6p
//   2) 00181.c at pad 1056 (pos 21 of 29 in f0-1056), t6s vs t6p
// Consumes raw logs + pinned manifests only; runs no compiler.
#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_ARMS = 6,
    MAX_COPIES = 4,
    MAX_ROUNDS = 28,
    MAX_FILES = 32,
    MAX_LINE = 1024,
    MAX_PATH = 512,
    HEX_LEN = 65,
};

static const char* const ARM_NAMES[MAX_ARMS] = {
    "t4p",
    "t4s",
    "t5p",
    "t5s",
    "t6p",
    "t6s",
};

static const char* const ROT_ORDERS[6] = {
    "015243",
    "120354",
    "231405",
    "342510",
    "453021",
    "504132",
};

static const char ROT_SEQ[MAX_ROUNDS + 1] = "0134245150231340451202353401";
static const char COPY_SEQ[MAX_ROUNDS + 1] = "0123123023013012012312302301";

typedef struct CaseLog CaseLog;
struct CaseLog
{
    int pad;
    int count;
    int target_pos;
    char list_name[24];
    char target_file[32];
    char expected_list_sha[HEX_LEN];
    char expected_t6p_sha[HEX_LEN];
    char expected_t6s_sha[HEX_LEN];
    char files[MAX_FILES][32];
    int minor[MAX_FILES][MAX_ARMS][MAX_ROUNDS];
    long long obj_bytes[MAX_FILES][MAX_ARMS][MAX_ROUNDS];
    int self_minflt[MAX_ARMS][MAX_ROUNDS];
};

static void die(const char* msg, const char* ctx)
{
    fprintf(stderr, "audit_baseline error: %s (%s)\n", msg, ctx ? ctx : "-");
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

static int cmp_int(const void* a, const void* b)
{
    int va = *(const int*)a;
    int vb = *(const int*)b;
    return (va > vb) - (va < vb);
}

static int median2(const int* vals, int n)
{
    int tmp[MAX_ROUNDS];
    if (n <= 0 || n > MAX_ROUNDS)
    {
        die("invalid median count", "-");
    }
    memcpy(tmp, vals, (size_t)n * sizeof(int));
    qsort(tmp, (size_t)n, sizeof(int), cmp_int);
    int res = 0;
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

static void load_target_sha(const char* manifest, const char* key, char out[HEX_LEN])
{
    FILE* f = must_open(manifest, "r");
    char line[MAX_LINE];
    int found = 0;
    while (fgets(line, sizeof(line), f))
    {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n')
        {
            line[--len] = '\0';
        }
        if (len < 67 || line[64] != ' ' || line[65] != ' ')
        {
            die("bad sha256 line", manifest);
        }
        if (strcmp(line + 66, key) == 0)
        {
            memcpy(out, line, 64);
            out[64] = '\0';
            found += 1;
        }
    }
    fclose(f);
    if (found != 1)
    {
        die("expected exactly one sha256 match", key);
    }
}

static void load_focus_list(const char* focus_path, CaseLog* cl)
{
    FILE* f = must_open(focus_path, "r");
    char line[MAX_LINE];
    if (!fgets(line, sizeof(line), f) ||
        strcmp(line, "level\tpad\tinput\tprior_direct\tconditionals\n") != 0)
    {
        die("bad focus header", focus_path);
    }
    int n = 0;
    int tpos = 0;
    while (fgets(line, sizeof(line), f))
    {
        int lvl = -1;
        int pad = -1;
        int prior = 0;
        int cond = 0;
        char fname[32];
        if (sscanf(line, "%d\t%d\t%31s\t%d\t%d", &lvl, &pad, fname, &prior, &cond) != 5)
        {
            die("bad focus row", line);
        }
        if (lvl == 0 && pad == cl->pad)
        {
            if (n >= MAX_FILES)
            {
                die("too many focus entries", focus_path);
            }
            snprintf(cl->files[n], sizeof(cl->files[n]), "%s", fname);
            n += 1;
            if (strcmp(fname, cl->target_file) == 0)
            {
                tpos = n;
            }
        }
    }
    fclose(f);
    if (n != cl->count || tpos != cl->target_pos)
    {
        die("focus list count or target position mismatch", cl->list_name);
    }
}

static void verify_schedule_file(const char* sched_path)
{
    FILE* f = must_open(sched_path, "r");
    char line[MAX_LINE];
    if (!fgets(line, sizeof(line), f))
    {
        die("empty schedule file", sched_path);
    }
    int s = 0;
    while (fgets(line, sizeof(line), f))
    {
        int wave = 0;
        int rnd = 0;
        int cyc = 0;
        int row = 0;
        int rot = 0;
        int copy = 0;
        int pos_p = 0;
        int pos_s = 0;
        char rel[8];
        char a0[8];
        char a1[8];
        char f0[16];
        char f1[16];
        if (sscanf(line, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%7s\t%7s\t%7s\t%15s\t%15s",
                   &wave, &rnd, &cyc, &row, &rot, &copy, &pos_p, &pos_s, rel, a0, a1, f0, f1) != 13)
        {
            die("bad schedule row", line);
        }
        int exp_cyc = s / 4;
        int exp_row = s % 4;
        int exp_wave = exp_cyc;
        int exp_rot = ROT_SEQ[s] - '0';
        int exp_copy = COPY_SEQ[s] - '0';
        const char* o = ROT_ORDERS[exp_rot];
        int exp_p = (int)(strchr(o, '4') - o);
        int exp_s = (int)(strchr(o, '5') - o);
        const char* exp_rel = (exp_p < exp_s) ? "PS" : "SP";
        if (wave != exp_wave || rnd != s || cyc != exp_cyc || row != exp_row ||
            rot != exp_rot || copy != exp_copy || pos_p != exp_p || pos_s != exp_s ||
            strcmp(rel, exp_rel) != 0)
        {
            die("schedule mismatch against f9debacd24 design", line);
        }
        s += 1;
    }
    fclose(f);
    if (s != MAX_ROUNDS)
    {
        die("schedule row count != 28", sched_path);
    }
}

static void read_raw_log(const char* log_path, CaseLog* cl)
{
    FILE* f = must_open(log_path, "r");
    char line[MAX_LINE];

    // Header line: # block 0 O0 pad P list NAME COUNT SHA DIR
    if (!fgets(line, sizeof(line), f))
    {
        die("empty raw log", log_path);
    }
    int blk = -1;
    int lvl = -1;
    int pad = -1;
    int cnt = -1;
    char lname[32];
    char lsha[HEX_LEN];
    char dir[128];
    if (sscanf(line, "# block %d O%d pad %d list %31s %d %64s %127s",
               &blk, &lvl, &pad, lname, &cnt, lsha, dir) != 7 ||
        blk != 0 || lvl != 0 || pad != cl->pad ||
        strcmp(lname, cl->list_name) != 0 || cnt != cl->count ||
        strcmp(lsha, cl->expected_list_sha) != 0)
    {
        die("raw log header mismatch", line);
    }

    // 24 copy lines: # copy ARM COPY INO SHA
    unsigned long long inodes[MAX_ARMS][MAX_COPIES];
    unsigned long long seen[MAX_ARMS * MAX_COPIES];
    int nseen = 0;
    for (int a = 0; a < MAX_ARMS; a += 1)
    {
        for (int c = 0; c < MAX_COPIES; c += 1)
        {
            if (!fgets(line, sizeof(line), f))
            {
                die("unexpected EOF in copy header", log_path);
            }
            char arm[16];
            int cidx = -1;
            unsigned long long ino = 0;
            char sha[HEX_LEN];
            if (sscanf(line, "# copy %15s %d %llu %64s", arm, &cidx, &ino, sha) != 4 ||
                strcmp(arm, ARM_NAMES[a]) != 0 || cidx != c || ino == 0)
            {
                die("bad copy line", line);
            }
            for (int j = 0; j < nseen; j += 1)
            {
                if (seen[j] == ino)
                {
                    die("duplicate copy inode", line);
                }
            }
            seen[nseen] = ino;
            nseen += 1;
            inodes[a][c] = ino;
            if (a == 4 && strcmp(sha, cl->expected_t6p_sha) != 0)
            {
                die("t6p sha256 mismatch", sha);
            }
            if (a == 5 && strcmp(sha, cl->expected_t6s_sha) != 0)
            {
                die("t6s sha256 mismatch", sha);
            }
        }
    }

    // 28 samples x 6 arms
    for (int s = 0; s < MAX_ROUNDS; s += 1)
    {
        int cyc = s / 4;
        int row = s % 4;
        int copy = COPY_SEQ[s] - '0';
        int rot = ROT_SEQ[s] - '0';
        for (int pos = 0; pos < MAX_ARMS; pos += 1)
        {
            int a = ROT_ORDERS[rot][pos] - '0';
            if (!fgets(line, sizeof(line), f))
            {
                die("unexpected EOF before slot", log_path);
            }
            int sc = -1;
            int sr = -1;
            int sp = -1;
            int sk = -1;
            char sarm[16];
            if (sscanf(line, "# slot %d %d %d %15s %d", &sc, &sr, &sp, sarm, &sk) != 5 ||
                sc != cyc || sr != row || sp != pos ||
                strcmp(sarm, ARM_NAMES[a]) != 0 || sk != copy)
            {
                die("slot line mismatch", line);
            }
            int child_sum = 0;
            for (int i = 0; i < cl->count; i += 1)
            {
                if (!fgets(line, sizeof(line), f))
                {
                    die("unexpected EOF in child rows", log_path);
                }
                int idx = 0;
                int mn = 0;
                int mj = 0;
                long long ob = 0;
                if (sscanf(line, "%d\t%d\t%d\t%lld", &idx, &mn, &mj, &ob) != 4 ||
                    idx != i + 1 || mn <= 0 || mj != 0 || ob <= 0)
                {
                    die("bad child row or non-zero major fault", line);
                }
                cl->minor[i][a][s] = mn;
                cl->obj_bytes[i][a][s] = ob;
                child_sum += mn;
            }
            // VERIFY_START
            if (!fgets(line, sizeof(line), f))
            {
                die("missing VERIFY_START", log_path);
            }
            char vbin[256];
            unsigned long long vino = 0;
            char vpfx[16];
            int vargc = 0;
            int vptrs = 0;
            int vbytes = 0;
            int vprocs = 0;
            char vsha[HEX_LEN];
            char exp_bin[256];
            snprintf(exp_bin, sizeof(exp_bin), "%s/a%02dc%02d", dir, a, copy);
            if (sscanf(line, "VERIFY_START bin=%255s ino=%llu prefix=%15s argc=%d stack_ptrs=%d stack_bytes=%d expected_procs=%d list_sha256=%64s",
                       vbin, &vino, vpfx, &vargc, &vptrs, &vbytes, &vprocs, vsha) != 8 ||
                strcmp(vbin, exp_bin) != 0 || vino != inodes[a][copy] ||
                strcmp(vpfx, "00") != 0 || vargc != 7 || vptrs != 12 ||
                vbytes != 332 || vprocs != cl->count || strcmp(vsha, lsha) != 0)
            {
                die("VERIFY_START mismatch", line);
            }
            // VERIFY_DONE
            if (!fgets(line, sizeof(line), f))
            {
                die("missing VERIFY_DONE", log_path);
            }
            int dprocs = 0;
            char dsha[HEX_LEN];
            if (sscanf(line, "VERIFY_DONE spawned_processes=%d list_sha256=%64s", &dprocs, dsha) != 2 ||
                dprocs != cl->count || strcmp(dsha, lsha) != 0)
            {
                die("VERIFY_DONE mismatch", line);
            }
            // RUSAGE
            if (!fgets(line, sizeof(line), f))
            {
                die("missing RUSAGE", log_path);
            }
            int smin = -1;
            int smaj = -1;
            int cmin = -1;
            int cmaj = -1;
            if (sscanf(line, "RUSAGE self_minflt=%d self_majflt=%d child_minflt=%d child_majflt=%d",
                       &smin, &smaj, &cmin, &cmaj) != 4 ||
                smin < 0 || smaj != 0 || cmin != child_sum || cmaj != 0)
            {
                die("RUSAGE reconciliation failed", line);
            }
            cl->self_minflt[a][s] = smin;
        }
    }

    // # end N
    if (!fgets(line, sizeof(line), f))
    {
        die("missing # end", log_path);
    }
    int end_n = 0;
    if (sscanf(line, "# end %d", &end_n) != 1 || end_n != MAX_ARMS * MAX_ROUNDS * cl->count)
    {
        die("bad # end count", line);
    }
    if (fgets(line, sizeof(line), f) != NULL)
    {
        die("trailing data after # end", log_path);
    }
    fclose(f);
}

static void emit_rounds(const char* out_path, const CaseLog* cl)
{
    FILE* f = must_open(out_path, "w");
    fprintf(f, "wave\tround\tcycle\trow\trot\tcopy\torig_pos_t6p\torig_pos_t6s\trel_order\tt6p_minflt\tt6s_minflt\tdiff_t6s_minus_t6p\tt6p_obj_bytes\tt6s_obj_bytes\tt6p_self_minflt\tt6s_self_minflt\n");
    int ti = cl->target_pos - 1;
    for (int s = 0; s < MAX_ROUNDS; s += 1)
    {
        int cyc = s / 4;
        int row = s % 4;
        int wave = cyc;
        int rot = ROT_SEQ[s] - '0';
        int copy = COPY_SEQ[s] - '0';
        const char* o = ROT_ORDERS[rot];
        int pos_p = (int)(strchr(o, '4') - o);
        int pos_s = (int)(strchr(o, '5') - o);
        const char* rel = (pos_p < pos_s) ? "PS" : "SP";
        int vp = cl->minor[ti][4][s];
        int vs = cl->minor[ti][5][s];
        long long op = cl->obj_bytes[ti][4][s];
        long long os = cl->obj_bytes[ti][5][s];
        if (op != os)
        {
            die("target obj_bytes differ between t6p and t6s", cl->target_file);
        }
        fprintf(f, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%d\t%d\t%d\t%lld\t%lld\t%d\t%d\n",
                wave, s, cyc, row, rot, copy, pos_p, pos_s, rel,
                vp, vs, vs - vp, op, os,
                cl->self_minflt[4][s], cl->self_minflt[5][s]);
    }
    fclose(f);
}

static void emit_summary_for_case(FILE* f, const CaseLog* cl)
{
    int ti = cl->target_pos - 1;
    int svals[MAX_ROUNDS];
    memcpy(svals, cl->minor[ti][5], sizeof(svals));
    int smed2 = median2(svals, MAX_ROUNDS);
    int ssum = 0;
    for (int s = 0; s < MAX_ROUNDS; s += 1)
    {
        ssum += svals[s];
    }

    // All 5 controls vs t6s (overall 28 rounds)
    for (int ref = 0; ref < 5; ref += 1)
    {
        int rvals[MAX_ROUNDS];
        memcpy(rvals, cl->minor[ti][ref], sizeof(rvals));
        int rmed2 = median2(rvals, MAX_ROUNDS);
        int rsum = 0;
        int dsum = 0;
        int lo = 0;
        int eq = 0;
        int hi = 0;
        for (int s = 0; s < MAX_ROUNDS; s += 1)
        {
            rsum += rvals[s];
            int d = svals[s] - rvals[s];
            dsum += d;
            if (d < 0)
            {
                lo += 1;
            }
            else if (d > 0)
            {
                hi += 1;
            }
            else
            {
                eq += 1;
            }
        }
        fprintf(f, "%d\t%s\t%d/%d\tall_28\t%s\t28\t%.1f\t%.1f\t%.1f\t%.4f\t%.4f\t%d\t%.4f\t%d/%d/%d\t%d\t%d\n",
                cl->pad, cl->target_file, cl->target_pos, cl->count,
                ARM_NAMES[ref],
                0.5 * (double)rmed2, 0.5 * (double)smed2, 0.5 * (double)(smed2 - rmed2),
                (double)rsum / 28.0, (double)ssum / 28.0,
                dsum, (double)dsum / 28.0,
                lo, eq, hi,
                smed2 > rmed2 ? 1 : 0,
                dsum >= 15 ? 1 : 0);
    }

    // Per-copy strata for t6s vs t6p (7 rounds each)
    for (int c = 0; c < MAX_COPIES; c += 1)
    {
        int rp[7];
        int rs[7];
        int k = 0;
        int rsum = 0;
        int csum = 0;
        int dsum = 0;
        int lo = 0;
        int eq = 0;
        int hi = 0;
        for (int s = 0; s < MAX_ROUNDS; s += 1)
        {
            if (COPY_SEQ[s] - '0' == c)
            {
                rp[k] = cl->minor[ti][4][s];
                rs[k] = cl->minor[ti][5][s];
                rsum += rp[k];
                csum += rs[k];
                int d = rs[k] - rp[k];
                dsum += d;
                if (d < 0) lo += 1;
                else if (d > 0) hi += 1;
                else eq += 1;
                k += 1;
            }
        }
        int rmed2 = median2(rp, 7);
        int cmed2 = median2(rs, 7);
        fprintf(f, "%d\t%s\t%d/%d\tcopy_%d\tt6p\t7\t%.1f\t%.1f\t%.1f\t%.4f\t%.4f\t%d\t%.4f\t%d/%d/%d\t-\t-\n",
                cl->pad, cl->target_file, cl->target_pos, cl->count,
                c,
                0.5 * (double)rmed2, 0.5 * (double)cmed2, 0.5 * (double)(cmed2 - rmed2),
                (double)rsum / 7.0, (double)csum / 7.0,
                dsum, (double)dsum / 7.0,
                lo, eq, hi);
    }

    // Relative order strata (PS vs SP, 14 rounds each) for t6s vs t6p
    for (int ord_i = 0; ord_i < 2; ord_i += 1)
    {
        const char* want_rel = (ord_i == 0) ? "PS" : "SP";
        int rp[14];
        int rs[14];
        int k = 0;
        int rsum = 0;
        int csum = 0;
        int dsum = 0;
        int lo = 0;
        int eq = 0;
        int hi = 0;
        for (int s = 0; s < MAX_ROUNDS; s += 1)
        {
            int rot = ROT_SEQ[s] - '0';
            const char* o = ROT_ORDERS[rot];
            int pos_p = (int)(strchr(o, '4') - o);
            int pos_s = (int)(strchr(o, '5') - o);
            const char* rel = (pos_p < pos_s) ? "PS" : "SP";
            if (strcmp(rel, want_rel) == 0)
            {
                rp[k] = cl->minor[ti][4][s];
                rs[k] = cl->minor[ti][5][s];
                rsum += rp[k];
                csum += rs[k];
                int d = rs[k] - rp[k];
                dsum += d;
                if (d < 0) lo += 1;
                else if (d > 0) hi += 1;
                else eq += 1;
                k += 1;
            }
        }
        int rmed2 = median2(rp, 14);
        int cmed2 = median2(rs, 14);
        fprintf(f, "%d\t%s\t%d/%d\torder_%s\tt6p\t14\t%.1f\t%.1f\t%.1f\t%.4f\t%.4f\t%d\t%.4f\t%d/%d/%d\t-\t-\n",
                cl->pad, cl->target_file, cl->target_pos, cl->count,
                want_rel,
                0.5 * (double)rmed2, 0.5 * (double)cmed2, 0.5 * (double)(cmed2 - rmed2),
                (double)rsum / 14.0, (double)csum / 14.0,
                dsum, (double)dsum / 14.0,
                lo, eq, hi);
    }
}

static void emit_list_context(FILE* f, const CaseLog* cl)
{
    for (int i = 0; i < cl->count; i += 1)
    {
        int pmed2 = median2(cl->minor[i][4], MAX_ROUNDS);
        int smed2 = median2(cl->minor[i][5], MAX_ROUNDS);
        int pmin = INT_MAX;
        int pmax = 0;
        int smin = INT_MAX;
        int smax = 0;
        int psum = 0;
        int ssum = 0;
        int dsum = 0;
        int lo = 0;
        int eq = 0;
        int hi = 0;
        for (int s = 0; s < MAX_ROUNDS; s += 1)
        {
            int vp = cl->minor[i][4][s];
            int vs = cl->minor[i][5][s];
            if (vp < pmin) pmin = vp;
            if (vp > pmax) pmax = vp;
            if (vs < smin) smin = vs;
            if (vs > smax) smax = vs;
            psum += vp;
            ssum += vs;
            int d = vs - vp;
            dsum += d;
            if (d < 0) lo += 1;
            else if (d > 0) hi += 1;
            else eq += 1;
        }
        fprintf(f, "%d\t%s\t%d\t%d\t%s\t%d\t%d\t%.1f\t%d\t%.4f\t%d\t%.1f\t%d\t%.4f\t%.1f\t%d\t%.4f\t%d/%d/%d\t%d\t%d\n",
                cl->pad, cl->list_name, i + 1, (i + 1 == cl->target_pos) ? 1 : 0,
                cl->files[i], cl->count,
                pmin, 0.5 * (double)pmed2, pmax, (double)psum / 28.0,
                smin, 0.5 * (double)smed2, smax, (double)ssum / 28.0,
                0.5 * (double)(smed2 - pmed2), dsum, (double)dsum / 28.0,
                lo, eq, hi,
                smed2 > pmed2 ? 1 : 0,
                dsum >= 15 ? 1 : 0);
    }
}

int main(int argc, char** argv)
{
    if (argc != 5)
    {
        fprintf(stderr, "usage: audit_baseline RAW_F0_0 RAW_F0_1056 PINS_DIR OUT_DIR\n");
        return 2;
    }
    const char* raw0 = argv[1];
    const char* raw1056 = argv[2];
    const char* pins = argv[3];
    const char* out = argv[4];

    char path[MAX_PATH];
    snprintf(path, sizeof(path), "%s/schedule-28.tsv", pins);
    verify_schedule_file(path);

    static CaseLog c0;
    static CaseLog c1056;
    memset(&c0, 0, sizeof(c0));
    memset(&c1056, 0, sizeof(c1056));

    c0.pad = 0;
    c0.count = 23;
    c0.target_pos = 4;
    snprintf(c0.list_name, sizeof(c0.list_name), "f0-0");
    snprintf(c0.target_file, sizeof(c0.target_file), "00068.c");
    snprintf(c0.expected_list_sha, sizeof(c0.expected_list_sha),
             "f849bd9f6a1eb6bfed96b5067cf4ae875f9a3eeccc2a8f9e93a7189212dbc153");

    c1056.pad = 1056;
    c1056.count = 29;
    c1056.target_pos = 21;
    snprintf(c1056.list_name, sizeof(c1056.list_name), "f0-1056");
    snprintf(c1056.target_file, sizeof(c1056.target_file), "00181.c");
    snprintf(c1056.expected_list_sha, sizeof(c1056.expected_list_sha),
             "cb1f2c466731bb5ee32f1d17e7c19e039b981bb770f5e95c3910e5736ce35638");

    snprintf(path, sizeof(path), "%s/target-images.sha256", pins);
    load_target_sha(path, "t6p/p0/buster-cc", c0.expected_t6p_sha);
    load_target_sha(path, "t6s/p0/buster-cc", c0.expected_t6s_sha);
    load_target_sha(path, "t6p/p1056/buster-cc", c1056.expected_t6p_sha);
    load_target_sha(path, "t6s/p1056/buster-cc", c1056.expected_t6s_sha);

    snprintf(path, sizeof(path), "%s/focus-disputed.tsv", pins);
    load_focus_list(path, &c0);
    load_focus_list(path, &c1056);

    read_raw_log(raw0, &c0);
    read_raw_log(raw1056, &c1056);

    snprintf(path, sizeof(path), "%s/rounds-p0-00068.tsv", out);
    emit_rounds(path, &c0);
    snprintf(path, sizeof(path), "%s/rounds-p1056-00181.tsv", out);
    emit_rounds(path, &c1056);

    snprintf(path, sizeof(path), "%s/summary-f9debacd24.tsv", out);
    FILE* fsum = must_open(path, "w");
    fprintf(fsum, "pad\ttarget\tpos\tstratum\tcontrol\trounds\tref_med\tt6s_med\td_med\tref_mean\tt6s_mean\tsum_d\tmean_d\tL_E_H\told_med_veto\toffline_mean_veto\n");
    emit_summary_for_case(fsum, &c0);
    emit_summary_for_case(fsum, &c1056);
    fclose(fsum);

    snprintf(path, sizeof(path), "%s/list-context-f9debacd24.tsv", out);
    FILE* fctx = must_open(path, "w");
    fprintf(fctx, "pad\tlist\tpos\tis_target\tinput\tlist_len\tt6p_min\tt6p_med\tt6p_max\tt6p_mean\tt6s_min\tt6s_med\tt6s_max\tt6s_mean\td_med\tsum_d\tmean_d\tL_E_H\told_med_veto\toffline_mean_veto\n");
    emit_list_context(fctx, &c0);
    emit_list_context(fctx, &c1056);
    fclose(fctx);

    printf("BASELINE_AUDIT_OK p0=3864 p1056=4872\n");
    return 0;
}
