// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// Auditable low-overhead C count driver for buster#7195 (Step 1 of #7187).
// Executes orthogonal Latin-square rotated Zen 5 hardware counter schedules at pad 0 across Series A, B, C, and D:
//   - Confirmed Zen 5 non-multiplexed event groups G1..G4 (<= 5 HW events/group; ZERO generic 0x81).
//   - 4 genuine non-reflink byte copies per arm (O_EXCL, distinct inodes, identical SHA-256, equal-length paths).
//   - Sanitized deterministic environment (PATH, LC_ALL=C, SOURCE_DATE_EPOCH=1700000000) + exact single-byte
//     stack footprint equalization across all K arms (and inner child stack equalization for C-ctest220).
//   - Two consecutive fresh processes per slot: Process 1 uncounted, Process 2 directly under `perf stat -j`
//     (NO shell or taskset in counter scope; driver pins itself to --cpu and verifies SMT sibling offline).
//   - Strict real-time validation of `perf stat -j` (pcnt-running >= 99.5%, event-runtime > 0, G1 user/kernel
//     split, G2 op-cache bounds, G3 L2 IC+DC algebraic identity, G4 ex_ret_ops plausibility).
//   - Raw JSONL + per-slot TSV written before any aggregation; supports cycle-boundary splitting (--cycle-start /
//     --cycle-count) for short benchpress exclusive.sh holds.
//   - Safe --self-test and --dry-run modes for minipc preflight (ZERO perf execution).
#define _GNU_SOURCE
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <sched.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define WF_CNT_MAX_ARMS 16u
#define WF_CNT_COPIES 4u
#define WF_CNT_MAX_ARGS 64u
#define WF_CNT_MAX_EVENTS 12u
#define WF_CNT_COPY_BUF 262144u

typedef enum WfCntGroupId
{
    WF_GRP_INVALID = 0,
    WF_GRP_G1 = 1,
    WF_GRP_G2 = 2,
    WF_GRP_G3 = 3,
    WF_GRP_G4 = 4
} WfCntGroupId;

typedef struct WfCntGroupDef WfCntGroupDef;
struct WfCntGroupDef
{
    WfCntGroupId id;
    const char* name;
    const char* events_csv;
    uint32_t event_count;
};

static const WfCntGroupDef g_wf_cnt_groups[4] = {
    {
        WF_GRP_G1,
        "G1",
        "cycles:u,cycles:k,instructions:u,ex_ret_brn:u,ex_ret_brn_misp:u,page-faults,minor-faults",
        7u
    },
    {
        WF_GRP_G2,
        "G2",
        "ic_tag_hit_miss.instruction_cache_miss:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u,op_cache_hit_miss.op_cache_miss:u,op_cache_hit_miss.all_op_cache_accesses:u",
        5u
    },
    {
        WF_GRP_G3,
        "G3",
        "l2_cache_req_stat.ic_access_in_l2:u,l2_cache_req_stat.ic_hit_in_l2:u,l2_cache_req_stat.dc_access_in_l2:u,l2_cache_req_stat.dc_hit_in_l2:u,l2_cache_req_stat.ic_dc_miss_in_l2:u",
        5u
    },
    {
        WF_GRP_G4,
        "G4",
        "ex_ret_ops:u,instructions:u,cycles:u",
        3u
    }
};

// Standalone FIPS 180-4 SHA-256
typedef struct WfCntSha256 WfCntSha256;
struct WfCntSha256
{
    uint32_t h[8];
    uint64_t total_len;
    uint8_t buf[64];
    uint32_t buf_len;
};

static inline uint32_t wf_cnt_rotr(uint32_t x, uint32_t n)
{
    return (x >> n) | (x << (32u - n));
}

static void wf_cnt_sha256_block(WfCntSha256* ctx, const uint8_t blk[64])
{
    static const uint32_t k[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
    };
    uint32_t w[64];
    for (uint32_t i = 0u; i < 16u; i += 1u)
    {
        w[i] = ((uint32_t)blk[i * 4u] << 24) | ((uint32_t)blk[i * 4u + 1u] << 16) |
               ((uint32_t)blk[i * 4u + 2u] << 8) | (uint32_t)blk[i * 4u + 3u];
    }
    for (uint32_t i = 16u; i < 64u; i += 1u)
    {
        const uint32_t s0 = wf_cnt_rotr(w[i - 15u], 7u) ^ wf_cnt_rotr(w[i - 15u], 18u) ^ (w[i - 15u] >> 3);
        const uint32_t s1 = wf_cnt_rotr(w[i - 2u], 17u) ^ wf_cnt_rotr(w[i - 2u], 19u) ^ (w[i - 2u] >> 10);
        w[i] = w[i - 16u] + s0 + w[i - 7u] + s1;
    }
    uint32_t a = ctx->h[0];
    uint32_t b = ctx->h[1];
    uint32_t c = ctx->h[2];
    uint32_t d = ctx->h[3];
    uint32_t e = ctx->h[4];
    uint32_t f = ctx->h[5];
    uint32_t g = ctx->h[6];
    uint32_t hh = ctx->h[7];
    for (uint32_t i = 0u; i < 64u; i += 1u)
    {
        const uint32_t s1 = wf_cnt_rotr(e, 6u) ^ wf_cnt_rotr(e, 11u) ^ wf_cnt_rotr(e, 25u);
        const uint32_t ch = (e & f) ^ ((~e) & g);
        const uint32_t t1 = hh + s1 + ch + k[i] + w[i];
        const uint32_t s0 = wf_cnt_rotr(a, 2u) ^ wf_cnt_rotr(a, 13u) ^ wf_cnt_rotr(a, 22u);
        const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t t2 = s0 + maj;
        hh = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    ctx->h[0] += a;
    ctx->h[1] += b;
    ctx->h[2] += c;
    ctx->h[3] += d;
    ctx->h[4] += e;
    ctx->h[5] += f;
    ctx->h[6] += g;
    ctx->h[7] += hh;
}

static bool wf_cnt_sha256_file(const char* path, char hex_out[65])
{
    bool ok = false;
    hex_out[0] = '\0';
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd >= 0)
    {
        WfCntSha256 ctx;
        ctx.h[0] = 0x6a09e667u;
        ctx.h[1] = 0xbb67ae85u;
        ctx.h[2] = 0x3c6ef372u;
        ctx.h[3] = 0xa54ff53au;
        ctx.h[4] = 0x510e527fu;
        ctx.h[5] = 0x9b05688cu;
        ctx.h[6] = 0x1f83d9abu;
        ctx.h[7] = 0x5be0cd19u;
        ctx.total_len = 0u;
        ctx.buf_len = 0u;

        uint8_t* const rbuf = (uint8_t*)malloc(65536u);
        bool read_ok = rbuf != NULL;
        while (read_ok)
        {
            const ssize_t n = read(fd, rbuf, 65536u);
            if (n < 0 && errno == EINTR)
            {
                continue;
            }
            if (n < 0)
            {
                read_ok = false;
            }
            else if (n == 0)
            {
                break;
            }
            else
            {
                ctx.total_len += (uint64_t)n;
                size_t pos = 0u;
                const size_t len = (size_t)n;
                if (ctx.buf_len > 0u)
                {
                    const size_t take = 64u - ctx.buf_len < len ? 64u - ctx.buf_len : len;
                    memcpy(ctx.buf + ctx.buf_len, rbuf, take);
                    ctx.buf_len += (uint32_t)take;
                    pos += take;
                    if (ctx.buf_len == 64u)
                    {
                        wf_cnt_sha256_block(&ctx, ctx.buf);
                        ctx.buf_len = 0u;
                    }
                }
                while (pos + 64u <= len)
                {
                    wf_cnt_sha256_block(&ctx, rbuf + pos);
                    pos += 64u;
                }
                if (pos < len)
                {
                    const size_t rem = len - pos;
                    memcpy(ctx.buf, rbuf + pos, rem);
                    ctx.buf_len = (uint32_t)rem;
                }
            }
        }
        free(rbuf);
        (void)close(fd);

        if (read_ok)
        {
            const uint64_t bits = ctx.total_len * 8u;
            ctx.buf[ctx.buf_len++] = 0x80u;
            if (ctx.buf_len > 56u)
            {
                memset(ctx.buf + ctx.buf_len, 0, 64u - ctx.buf_len);
                wf_cnt_sha256_block(&ctx, ctx.buf);
                ctx.buf_len = 0u;
            }
            memset(ctx.buf + ctx.buf_len, 0, 56u - ctx.buf_len);
            for (uint32_t i = 0u; i < 8u; i += 1u)
            {
                ctx.buf[56u + i] = (uint8_t)(bits >> (56u - i * 8u));
            }
            wf_cnt_sha256_block(&ctx, ctx.buf);
            static const char hd[] = "0123456789abcdef";
            for (uint32_t i = 0u; i < 8u; i += 1u)
            {
                for (uint32_t j = 0u; j < 8u; j += 1u)
                {
                    hex_out[i * 8u + j] = hd[(ctx.h[i] >> (28u - j * 4u)) & 0xfu];
                }
            }
            hex_out[64] = '\0';
            ok = true;
        }
    }
    return ok;
}

static const WfCntGroupDef* wf_cnt_find_group(const char* name)
{
    const WfCntGroupDef* found = NULL;
    if (name != NULL)
    {
        for (uint32_t i = 0u; i < 4u; i += 1u)
        {
            if (strcmp(g_wf_cnt_groups[i].name, name) == 0)
            {
                found = &g_wf_cnt_groups[i];
                break;
            }
        }
    }
    return found;
}

static bool wf_cnt_parse_u32(const char* s, uint32_t* out)
{
    bool ok = s != NULL && s[0] != '\0';
    uint64_t v = 0u;
    for (const char* p = s; ok && *p != '\0'; p += 1)
    {
        ok = *p >= '0' && *p <= '9';
        v = v * 10u + (uint64_t)(*p - '0');
        ok = ok && v <= UINT32_MAX;
    }
    if (ok)
    {
        *out = (uint32_t)v;
    }
    return ok;
}

// JSON helpers matching src/buster/tools/dev/bench.c (`perf stat -j` strict key-based parser)
static bool wf_cnt_json_get_str(const char* line, const char* key, char* out, size_t cap)
{
    bool ok = false;
    char pat[96];
    (void)snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char* p = strstr(line, pat);
    if (p != NULL)
    {
        p += strlen(pat);
        while (*p == ' ' || *p == '\t' || *p == ':')
        {
            p += 1;
        }
        if (*p == '"')
        {
            p += 1;
            size_t n = 0u;
            while (*p != '\0' && *p != '"' && n + 1u < cap)
            {
                if (*p == '\\' && p[1] != '\0')
                {
                    p += 1;
                }
                out[n++] = *p++;
            }
            out[n] = '\0';
            ok = *p == '"';
        }
    }
    return ok;
}

static bool wf_cnt_json_get_num(const char* line, const char* key, double* out)
{
    bool ok = false;
    char pat[96];
    (void)snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char* p = strstr(line, pat);
    if (p != NULL)
    {
        p += strlen(pat);
        while (*p == ' ' || *p == '\t' || *p == ':')
        {
            p += 1;
        }
        bool quoted = false;
        if (*p == '"')
        {
            quoted = true;
            p += 1;
        }
        char* endp = NULL;
        errno = 0;
        const double v = strtod(p, &endp);
        if (errno == 0 && endp != p && (!quoted || *endp == '"'))
        {
            *out = v;
            ok = true;
        }
    }
    return ok;
}

static bool wf_cnt_event_matches(const char* expected, const char* observed)
{
    bool match = strcmp(expected, observed) == 0;
    if (!match && strncmp(observed, "cpu/", 4u) == 0)
    {
        // Accept perf normalization "foo:u" <-> "cpu/foo/u" while preserving exact :u/:k modifier
        const char* const colon = strrchr(expected, ':');
        if (colon != NULL)
        {
            char alt[128];
            const int n = snprintf(alt, sizeof(alt), "cpu/%.*s/%s", (int)(colon - expected), expected, colon + 1);
            if (n > 0 && (size_t)n < sizeof(alt))
            {
                match = strcmp(alt, observed) == 0;
            }
        }
    }
    return match;
}

typedef struct WfCntPerfEv WfCntPerfEv;
struct WfCntPerfEv
{
    char name[96];
    double value;
    double pcnt_running;
    double runtime_ns;
    bool valid;
};

typedef struct WfCntPerfResult WfCntPerfResult;
struct WfCntPerfResult
{
    bool ok;
    uint32_t count;
    double min_pcnt;
    double l2_diff;
    WfCntPerfEv ev[WF_CNT_MAX_EVENTS];
    char err[256];
};

static WfCntPerfResult wf_cnt_parse_and_validate_perf_json(const char* text, const WfCntGroupDef* grp, double min_pcnt_req)
{
    WfCntPerfResult res;
    memset(&res, 0, sizeof(res));
    res.ok = true;
    res.min_pcnt = 100.0;

    char exp_copy[512];
    (void)snprintf(exp_copy, sizeof(exp_copy), "%s", grp->events_csv);
    char* tok = exp_copy;
    while (tok != NULL && *tok != '\0' && res.count < WF_CNT_MAX_EVENTS)
    {
        char* const comma = strchr(tok, ',');
        if (comma != NULL)
        {
            *comma = '\0';
        }
        (void)snprintf(res.ev[res.count].name, sizeof(res.ev[res.count].name), "%s", tok);
        res.count += 1u;
        tok = comma != NULL ? comma + 1 : NULL;
    }

    const char* line = text;
    while (res.ok && line != NULL && *line != '\0')
    {
        const char* const nl = strchr(line, '\n');
        const size_t llen = nl != NULL ? (size_t)(nl - line) : strlen(line);
        if (llen > 2u && llen < 2048u)
        {
            char buf[2048];
            memcpy(buf, line, llen);
            buf[llen] = '\0';
            char ev_name[96];
            if (wf_cnt_json_get_str(buf, "event", ev_name, sizeof(ev_name)))
            {
                for (uint32_t i = 0u; i < res.count; i += 1u)
                {
                    if (!wf_cnt_event_matches(res.ev[i].name, ev_name))
                    {
                        continue;
                    }
                    double val = 0.0;
                    double pcnt = -1.0;
                    double rt = 0.0;
                    if (!wf_cnt_json_get_num(buf, "counter-value", &val) || !isfinite(val) || val < 0.0)
                    {
                        res.ok = false;
                        (void)snprintf(res.err, sizeof(res.err), "non-numeric or negative counter-value for '%s'", ev_name);
                    }
                    else if (!wf_cnt_json_get_num(buf, "pcnt-running", &pcnt) || !isfinite(pcnt) || pcnt > 100.000001)
                    {
                        res.ok = false;
                        (void)snprintf(res.err, sizeof(res.err), "missing or invalid pcnt-running for '%s'", ev_name);
                    }
                    else if (!wf_cnt_json_get_num(buf, "event-runtime", &rt) || !isfinite(rt) || !(rt > 0.0))
                    {
                        res.ok = false;
                        (void)snprintf(res.err, sizeof(res.err), "missing or zero event-runtime for '%s'", ev_name);
                    }
                    else if (pcnt < min_pcnt_req)
                    {
                        res.ok = false;
                        (void)snprintf(res.err, sizeof(res.err), "event '%s' multiplexed: pcnt-running=%.2f%% < %.2f%%", ev_name, pcnt, min_pcnt_req);
                    }
                    else
                    {
                        res.ev[i].value = val;
                        res.ev[i].pcnt_running = pcnt;
                        res.ev[i].runtime_ns = rt;
                        res.ev[i].valid = true;
                        if (pcnt < res.min_pcnt)
                        {
                            res.min_pcnt = pcnt;
                        }
                    }
                    break;
                }
            }
        }
        line = nl != NULL ? nl + 1 : NULL;
    }

    for (uint32_t i = 0u; res.ok && i < res.count; i += 1u)
    {
        if (!res.ev[i].valid)
        {
            res.ok = false;
            (void)snprintf(res.err, sizeof(res.err), "missing event '%s' in perf stat -j output", res.ev[i].name);
        }
    }

    // Group-specific semantic invariants
    if (res.ok && grp->id == WF_GRP_G1)
    {
        const double cyc_u = res.ev[0].value;
        const double cyc_k = res.ev[1].value;
        const double ins_u = res.ev[2].value;
        const double brn_u = res.ev[3].value;
        const double misp_u = res.ev[4].value;
        if (!(cyc_u > 0.0) || !(cyc_k > 0.0) || !(ins_u > 0.0) || !(brn_u > 0.0))
        {
            res.ok = false;
            (void)snprintf(res.err, sizeof(res.err), "G1 zero core counter (cyc_u=%.0f cyc_k=%.0f ins_u=%.0f brn_u=%.0f)", cyc_u, cyc_k, ins_u, brn_u);
        }
        else if (misp_u > brn_u)
        {
            res.ok = false;
            (void)snprintf(res.err, sizeof(res.err), "G1 impossible mispredicts %.0f > branches %.0f", misp_u, brn_u);
        }
    }
    else if (res.ok && grp->id == WF_GRP_G2)
    {
        const double op_miss = res.ev[3].value;
        const double op_acc = res.ev[4].value;
        if (!(op_acc > 0.0) || op_miss > op_acc * 1.001 + 10.0)
        {
            res.ok = false;
            (void)snprintf(res.err, sizeof(res.err), "G2 invalid op-cache counts (miss=%.0f acc=%.0f)", op_miss, op_acc);
        }
    }
    else if (res.ok && grp->id == WF_GRP_G3)
    {
        const double ic_acc = res.ev[0].value;
        const double ic_hit = res.ev[1].value;
        const double dc_acc = res.ev[2].value;
        const double dc_hit = res.ev[3].value;
        const double ic_dc_miss = res.ev[4].value;
        const double expected_miss = (ic_acc - ic_hit) + (dc_acc - dc_hit);
        const double diff = fabs(expected_miss - ic_dc_miss);
        const double tol = 50.0 + 0.01 * (ic_dc_miss > expected_miss ? ic_dc_miss : expected_miss);
        res.l2_diff = expected_miss - ic_dc_miss;
        if (ic_hit > ic_acc * 1.001 + 10.0 || dc_hit > dc_acc * 1.001 + 10.0)
        {
            res.ok = false;
            (void)snprintf(res.err, sizeof(res.err), "G3 hits exceed accesses (ic=%.0f/%.0f dc=%.0f/%.0f)", ic_hit, ic_acc, dc_hit, dc_acc);
        }
        else if (diff > tol)
        {
            res.ok = false;
            (void)snprintf(res.err, sizeof(res.err), "G3 L2 IC+DC identity violated: (ic_miss+dc_miss)=%.0f vs ic_dc_miss=%.0f (diff=%.0f > tol=%.0f)",
                           expected_miss, ic_dc_miss, diff, tol);
        }
    }
    else if (res.ok && grp->id == WF_GRP_G4)
    {
        const double ops_u = res.ev[0].value;
        const double ins_u = res.ev[1].value;
        const double cyc_u = res.ev[2].value;
        if (!(ops_u > 0.0) || !(ins_u > 0.0) || !(cyc_u > 0.0))
        {
            res.ok = false;
            (void)snprintf(res.err, sizeof(res.err), "G4 zero counter (ops_u=%.0f ins_u=%.0f cyc_u=%.0f)", ops_u, ins_u, cyc_u);
        }
        else if (ops_u < 0.5 * ins_u || ops_u > 4.0 * ins_u)
        {
            res.ok = false;
            (void)snprintf(res.err, sizeof(res.err), "G4 implausible ops/insn ratio: ops=%.0f insns=%.0f", ops_u, ins_u);
        }
    }
    return res;
}

// Schedule orthogonality check: verifies every (arm, position, copy) triple occurs the exact same count over M cycles.
static bool wf_cnt_verify_schedule_balance(uint32_t k_arms, uint32_t m_cycles, uint32_t* out_per_cell)
{
    bool ok = k_arms > 0u && k_arms <= WF_CNT_MAX_ARMS && m_cycles > 0u && (m_cycles % WF_CNT_COPIES) == 0u;
    if (ok)
    {
        uint32_t counts[WF_CNT_MAX_ARMS][WF_CNT_MAX_ARMS][WF_CNT_COPIES];
        memset(counts, 0, sizeof(counts));
        for (uint32_t m = 0u; m < m_cycles; m += 1u)
        {
            for (uint32_t r = 0u; r < k_arms; r += 1u)
            {
                const uint32_t copy_id = (m + r) % WF_CNT_COPIES;
                for (uint32_t p = 0u; p < k_arms; p += 1u)
                {
                    const uint32_t arm = (p + k_arms - r) % k_arms;
                    counts[arm][p][copy_id] += 1u;
                }
            }
        }
        const uint32_t expect = m_cycles / WF_CNT_COPIES;
        for (uint32_t a = 0u; ok && a < k_arms; a += 1u)
        {
            for (uint32_t p = 0u; ok && p < k_arms; p += 1u)
            {
                for (uint32_t c = 0u; ok && c < WF_CNT_COPIES; c += 1u)
                {
                    ok = counts[a][p][c] == expect;
                }
            }
        }
        if (ok && out_per_cell != NULL)
        {
            *out_per_cell = expect;
        }
    }
    return ok;
}

// Non-reflink O_EXCL byte copy (matching src/buster/tools/dev/bench.c:wfb_copy_file)
static bool wf_cnt_copy_file_excl(const char* src, const char* dst, dev_t* out_dev, ino_t* out_ino)
{
    bool ok = false;
    const int in_fd = open(src, O_RDONLY | O_CLOEXEC);
    if (in_fd >= 0)
    {
        const int out_fd = open(dst, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0755);
        if (out_fd >= 0)
        {
            uint8_t* const buf = (uint8_t*)malloc(WF_CNT_COPY_BUF);
            bool failed = buf == NULL;
            uint64_t copied = 0u;
            while (!failed)
            {
                const ssize_t got = read(in_fd, buf, WF_CNT_COPY_BUF);
                if (got < 0 && errno == EINTR)
                {
                    continue;
                }
                if (got <= 0)
                {
                    failed = got < 0;
                    break;
                }
                ssize_t put = 0;
                while (!failed && put < got)
                {
                    const ssize_t n = write(out_fd, buf + put, (size_t)(got - put));
                    if (n < 0 && errno == EINTR)
                    {
                        continue;
                    }
                    failed = n <= 0;
                    put += n > 0 ? n : 0;
                }
                copied += (uint64_t)got;
            }
            free(buf);
            struct stat st;
            const bool fstat_ok = !failed && fstat(out_fd, &st) == 0 && S_ISREG(st.st_mode);
            const bool closed = close(out_fd) == 0;
            ok = !failed && fstat_ok && closed && copied > 0u;
            if (ok)
            {
                *out_dev = st.st_dev;
                *out_ino = st.st_ino;
            }
            else
            {
                (void)unlink(dst);
            }
        }
        (void)close(in_fd);
    }
    return ok;
}

typedef struct WfCntArm WfCntArm;
struct WfCntArm
{
    char name[64];
    char prefix[8]; // "no" or "cc"
    char src_bin[1024];
    char expect_bin_sha[65];
    char expect_obj_sha[65]; // "none" for ctest220
    char copy_paths[WF_CNT_COPIES][256];
    dev_t copy_devs[WF_CNT_COPIES];
    ino_t copy_inos[WF_CNT_COPIES];
    char out_path[256];
    off_t expected_obj_size;
    dev_t out_dev;
    ino_t out_ino;
    char* envp[8];
    char pad0[256];
    char pad1[256];
    size_t stack_ptrs;
    size_t stack_bytes;
};

typedef struct WfCntManifest WfCntManifest;
struct WfCntManifest
{
    char series[64];
    char workload[64];
    bool out_existing;
    uint32_t cycles;
    uint32_t copies;
    char launcher[1024];    // "none" or abs path
    char list_path[1024];   // "none" or abs path
    char list_sha256[65];   // "none" or 64-hex
    char args_raw[2048];
    char* args_toks[WF_CNT_MAX_ARGS];
    uint32_t args_count;
    WfCntArm arms[WF_CNT_MAX_ARMS];
    uint32_t arm_count;
};

static bool wf_cnt_load_manifest(const char* path, WfCntManifest* m)
{
    bool ok = false;
    memset(m, 0, sizeof(*m));
    (void)snprintf(m->launcher, sizeof(m->launcher), "none");
    (void)snprintf(m->list_path, sizeof(m->list_path), "none");
    (void)snprintf(m->list_sha256, sizeof(m->list_sha256), "none");

    FILE* const f = fopen(path, "r");
    if (f == NULL)
    {
        fprintf(stderr, "wf_count_driver: cannot open manifest '%s': %s\n", path, strerror(errno));
    }
    else
    {
        char line[4096];
        ok = true;
        bool has_out_state = false;
        while (ok && fgets(line, (int)sizeof(line), f) != NULL)
        {
            size_t len = strlen(line);
            while (len > 0u && (line[len - 1u] == '\n' || line[len - 1u] == '\r'))
            {
                line[--len] = '\0';
            }
            if (len == 0u || line[0] == '#')
            {
                continue;
            }
            if (strncmp(line, "series=", 7u) == 0)
            {
                (void)snprintf(m->series, sizeof(m->series), "%s", line + 7);
            }
            else if (strncmp(line, "workload=", 9u) == 0)
            {
                (void)snprintf(m->workload, sizeof(m->workload), "%s", line + 9);
            }
            else if (strncmp(line, "out_state=", 10u) == 0)
            {
                if (strcmp(line + 10, "existing") == 0)
                {
                    m->out_existing = true;
                    has_out_state = true;
                }
                else if (strcmp(line + 10, "new") == 0)
                {
                    m->out_existing = false;
                    has_out_state = true;
                }
                else
                {
                    fprintf(stderr, "wf_count_driver: invalid out_state '%s'\n", line + 10);
                    ok = false;
                }
            }
            else if (strncmp(line, "cycles=", 7u) == 0)
            {
                ok = wf_cnt_parse_u32(line + 7, &m->cycles);
            }
            else if (strncmp(line, "copies=", 7u) == 0)
            {
                ok = wf_cnt_parse_u32(line + 7, &m->copies) && m->copies == WF_CNT_COPIES;
            }
            else if (strncmp(line, "launcher=", 9u) == 0)
            {
                (void)snprintf(m->launcher, sizeof(m->launcher), "%s", line + 9);
            }
            else if (strncmp(line, "list_path=", 10u) == 0)
            {
                (void)snprintf(m->list_path, sizeof(m->list_path), "%s", line + 10);
            }
            else if (strncmp(line, "list_sha256=", 12u) == 0)
            {
                (void)snprintf(m->list_sha256, sizeof(m->list_sha256), "%s", line + 12);
            }
            else if (strncmp(line, "args=", 5u) == 0)
            {
                (void)snprintf(m->args_raw, sizeof(m->args_raw), "%s", line + 5);
            }
            else if (strncmp(line, "arm\t", 4u) == 0)
            {
                if (m->arm_count >= WF_CNT_MAX_ARMS)
                {
                    fprintf(stderr, "wf_count_driver: too many arms (> %u)\n", WF_CNT_MAX_ARMS);
                    ok = false;
                }
                else
                {
                    WfCntArm* const a = &m->arms[m->arm_count];
                    char* p = line + 4;
                    char* cols[5];
                    uint32_t nc = 0u;
                    while (nc < 5u && p != NULL)
                    {
                        cols[nc++] = p;
                        char* const tb = strchr(p, '\t');
                        if (tb != NULL)
                        {
                            *tb = '\0';
                            p = tb + 1;
                        }
                        else
                        {
                            p = NULL;
                        }
                    }
                    if (nc != 5u || (strcmp(cols[1], "no") != 0 && strcmp(cols[1], "cc") != 0) || cols[2][0] != '/')
                    {
                        fprintf(stderr, "wf_count_driver: malformed arm line in manifest\n");
                        ok = false;
                    }
                    else
                    {
                        (void)snprintf(a->name, sizeof(a->name), "%s", cols[0]);
                        (void)snprintf(a->prefix, sizeof(a->prefix), "%s", cols[1]);
                        (void)snprintf(a->src_bin, sizeof(a->src_bin), "%s", cols[2]);
                        (void)snprintf(a->expect_bin_sha, sizeof(a->expect_bin_sha), "%s", cols[3]);
                        (void)snprintf(a->expect_obj_sha, sizeof(a->expect_obj_sha), "%s", cols[4]);
                        m->arm_count += 1u;
                    }
                }
            }
            else
            {
                fprintf(stderr, "wf_count_driver: unknown manifest line '%s'\n", line);
                ok = false;
            }
        }
        (void)fclose(f);

        if (ok)
        {
            char* q = m->args_raw;
            while (*q != '\0' && m->args_count < WF_CNT_MAX_ARGS)
            {
                while (*q == ' ' || *q == '\t')
                {
                    q += 1;
                }
                if (*q == '\0')
                {
                    break;
                }
                m->args_toks[m->args_count++] = q;
                while (*q != '\0' && *q != ' ' && *q != '\t')
                {
                    q += 1;
                }
                if (*q != '\0')
                {
                    *q++ = '\0';
                }
            }
            ok = m->series[0] != '\0' && m->workload[0] != '\0' && has_out_state &&
                 m->cycles > 0u && m->copies == WF_CNT_COPIES && m->arm_count > 0u;
        }
    }
    return ok;
}

static uint32_t wf_cnt_build_target_argv(const WfCntManifest* m, uint32_t arm_idx, uint32_t copy_idx, char* argv_out[WF_CNT_MAX_ARGS + 20u])
{
    const WfCntArm* const a = &m->arms[arm_idx];
    uint32_t na = 0u;
    if (strcmp(m->launcher, "none") == 0)
    {
        argv_out[na++] = (char*)a->copy_paths[copy_idx];
        if (strcmp(a->prefix, "cc") == 0)
        {
            argv_out[na++] = (char*)"cc";
        }
        for (uint32_t i = 0u; i < m->args_count; i += 1u)
        {
            argv_out[na++] = m->args_toks[i];
        }
        argv_out[na++] = (char*)"-o";
        argv_out[na++] = (char*)a->out_path;
    }
    else
    {
        // Minimal timed C launcher for C-ctest220 (exact equal-length outer & inner args across all 6 arms!)
        const bool is_cc = strcmp(a->prefix, "cc") == 0;
        argv_out[na++] = (char*)m->launcher;
        argv_out[na++] = (char*)"--bin";
        argv_out[na++] = (char*)a->copy_paths[copy_idx];
        argv_out[na++] = (char*)"--list";
        argv_out[na++] = (char*)m->list_path;
        argv_out[na++] = (char*)"--expect-list-sha256";
        argv_out[na++] = (char*)m->list_sha256;
        argv_out[na++] = (char*)"--out";
        argv_out[na++] = (char*)a->out_path;
        argv_out[na++] = (char*)"--prefix";
        argv_out[na++] = (char*)a->prefix;
        argv_out[na++] = (char*)"--pad-ptrs";
        argv_out[na++] = (char*)(is_cc ? "1" : "2");
        argv_out[na++] = (char*)"--pad-bytes";
        argv_out[na++] = (char*)(is_cc ? "37" : "40");
        for (uint32_t i = 0u; i < m->args_count; i += 1u)
        {
            argv_out[na++] = m->args_toks[i];
        }
    }
    argv_out[na] = NULL;
    return na;
}

static void wf_cnt_stack_size(const char* exec_path, char* const* argv, char* const* envp, size_t* out_ptrs, size_t* out_bytes)
{
    size_t ptrs = 0u;
    size_t bytes = strlen(exec_path) + 1u;
    for (size_t i = 0u; argv[i] != NULL; i += 1u)
    {
        ptrs += 1u;
        bytes += strlen(argv[i]) + 1u;
    }
    for (size_t i = 0u; envp[i] != NULL; i += 1u)
    {
        ptrs += 1u;
        bytes += strlen(envp[i]) + 1u;
    }
    *out_ptrs = ptrs;
    *out_bytes = bytes;
}

// Equalizes (stack_ptrs, stack_bytes) across all K arms to the exact single byte!
static bool wf_cnt_equalize_all_arms(WfCntManifest* m)
{
    bool ok = true;
    static char env_path[] = "PATH=/usr/bin:/bin";
    static char env_lc[] = "LC_ALL=C";
    static char env_sde[] = "SOURCE_DATE_EPOCH=1700000000";

    size_t base_ptrs[WF_CNT_MAX_ARMS];
    size_t base_bytes[WF_CNT_MAX_ARMS];
    size_t max_ptrs = 0u;
    size_t max_bytes = 0u;

    for (uint32_t a = 0u; a < m->arm_count; a += 1u)
    {
        char* av[WF_CNT_MAX_ARGS + 20u];
        (void)wf_cnt_build_target_argv(m, a, 0u, av);
        char* base_env[4] = { env_path, env_lc, env_sde, NULL };
        wf_cnt_stack_size(av[0], av, base_env, &base_ptrs[a], &base_bytes[a]);
        if (base_ptrs[a] > max_ptrs)
        {
            max_ptrs = base_ptrs[a];
        }
        if (base_bytes[a] > max_bytes)
        {
            max_bytes = base_bytes[a];
        }
    }

    const size_t target_ptrs = max_ptrs + 1u;
    const size_t target_bytes = max_bytes + 64u;
    for (uint32_t a = 0u; ok && a < m->arm_count; a += 1u)
    {
        WfCntArm* const arm = &m->arms[a];
        const size_t need_ptrs = target_ptrs - base_ptrs[a];
        const size_t need_bytes = target_bytes - base_bytes[a];
        arm->envp[0] = env_path;
        arm->envp[1] = env_lc;
        arm->envp[2] = env_sde;
        if (need_ptrs == 1u && need_bytes >= 20u && need_bytes < sizeof(arm->pad0))
        {
            const size_t fill = need_bytes - 20u;
            (void)snprintf(arm->pad0, sizeof(arm->pad0), "BUSTER_SWEEP_PAD_0=");
            memset(arm->pad0 + 19, 'x', fill);
            arm->pad0[19u + fill] = '\0';
            arm->envp[3] = arm->pad0;
            arm->envp[4] = NULL;
        }
        else if (need_ptrs == 2u && need_bytes >= 40u && need_bytes - 20u < sizeof(arm->pad1))
        {
            const size_t fill = need_bytes - 40u;
            (void)snprintf(arm->pad0, sizeof(arm->pad0), "BUSTER_SWEEP_PAD_0=");
            (void)snprintf(arm->pad1, sizeof(arm->pad1), "BUSTER_SWEEP_PAD_1=");
            memset(arm->pad1 + 19, 'x', fill);
            arm->pad1[19u + fill] = '\0';
            arm->envp[3] = arm->pad0;
            arm->envp[4] = arm->pad1;
            arm->envp[5] = NULL;
        }
        else
        {
            fprintf(stderr, "wf_count_driver: unsupported stack delta for arm %u (need_ptrs=%zu need_bytes=%zu)\n", a, need_ptrs, need_bytes);
            ok = false;
        }
        if (ok)
        {
            char* av[WF_CNT_MAX_ARGS + 20u];
            (void)wf_cnt_build_target_argv(m, a, 0u, av);
            wf_cnt_stack_size(av[0], av, arm->envp, &arm->stack_ptrs, &arm->stack_bytes);
            if (arm->stack_ptrs != target_ptrs || arm->stack_bytes != target_bytes)
            {
                fprintf(stderr, "wf_count_driver: stack equalization mismatch on arm %u (%zu/%zu != %zu/%zu)\n",
                        a, arm->stack_ptrs, arm->stack_bytes, target_ptrs, target_bytes);
                ok = false;
            }
        }
    }
    return ok;
}

static bool wf_cnt_spawn_wait(const char* exec_path, char* const* argv, char* const* envp, bool quiet_stdout)
{
    bool ok = false;
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    if (quiet_stdout)
    {
        posix_spawn_file_actions_addopen(&fa, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
    }
    pid_t pid = 0;
    const int rc = posix_spawn(&pid, exec_path, &fa, NULL, argv, envp);
    posix_spawn_file_actions_destroy(&fa);
    if (rc != 0)
    {
        fprintf(stderr, "wf_count_driver: posix_spawn '%s' failed: %s\n", exec_path, strerror(rc));
    }
    else
    {
        int status = 0;
        while (wait4(pid, &status, 0, NULL) < 0)
        {
            if (errno != EINTR)
            {
                status = -1;
                break;
            }
        }
        if (status >= 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0)
        {
            ok = true;
        }
        else
        {
            fprintf(stderr, "wf_count_driver: child '%s' failed (status=%d)\n", exec_path, status);
        }
    }
    return ok;
}

static bool wf_cnt_pin_cpu_and_check_sibling(uint32_t cpu_id)
{
    bool ok = false;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET((int)cpu_id, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0)
    {
        fprintf(stderr, "wf_count_driver: sched_setaffinity(cpu=%u) failed: %s\n", cpu_id, strerror(errno));
    }
    else
    {
        char sib_path[128];
        (void)snprintf(sib_path, sizeof(sib_path), "/sys/devices/system/cpu/cpu%u/topology/thread_siblings_list", cpu_id);
        FILE* const f = fopen(sib_path, "r");
        if (f == NULL)
        {
            fprintf(stderr, "wf_count_driver: cannot read %s\n", sib_path);
        }
        else
        {
            char line[64];
            if (fgets(line, (int)sizeof(line), f) != NULL)
            {
                ok = true;
                char* p = line;
                while (ok && *p != '\0')
                {
                    while (*p != '\0' && !isdigit((unsigned char)*p))
                    {
                        p += 1;
                    }
                    if (*p == '\0')
                    {
                        break;
                    }
                    char* endp = NULL;
                    const unsigned long s = strtoul(p, &endp, 10);
                    p = endp;
                    if (s != (unsigned long)cpu_id)
                    {
                        char on_path[128];
                        (void)snprintf(on_path, sizeof(on_path), "/sys/devices/system/cpu/cpu%lu/online", s);
                        FILE* const of = fopen(on_path, "r");
                        int val = -1;
                        if (of != NULL)
                        {
                            (void)fscanf(of, "%d", &val);
                            (void)fclose(of);
                        }
                        if (val != 0)
                        {
                            fprintf(stderr, "wf_count_driver: SMT sibling cpu%lu of cpu%u is ONLINE (online=%d); refusing live run\n", s, cpu_id, val);
                            ok = false;
                        }
                    }
                }
            }
            (void)fclose(f);
        }
    }
    return ok;
}

static bool wf_cnt_check_elf64_file(const char* path, off_t* out_size, dev_t* out_dev, ino_t* out_ino)
{
    bool ok = false;
    struct stat st;
    if (lstat(path, &st) == 0 && S_ISREG(st.st_mode) && st.st_size >= 64)
    {
        const int fd = open(path, O_RDONLY | O_CLOEXEC);
        if (fd >= 0)
        {
            uint8_t hdr[20];
            const ssize_t n = read(fd, hdr, sizeof(hdr));
            (void)close(fd);
            if (n == 20 && hdr[0] == 0x7fu && hdr[1] == 'E' && hdr[2] == 'L' && hdr[3] == 'F' &&
                hdr[4] == 2u && hdr[5] == 1u && hdr[16] == 1u && hdr[17] == 0u && hdr[18] == 62u && hdr[19] == 0u)
            {
                *out_size = st.st_size;
                *out_dev = st.st_dev;
                *out_ino = st.st_ino;
                ok = true;
            }
        }
    }
    return ok;
}

static void wf_cnt_cleanup_priv(const char* priv_dir, const WfCntManifest* m)
{
    if (priv_dir[0] != '\0')
    {
        for (uint32_t a = 0u; a < m->arm_count; a += 1u)
        {
            if (m->arms[a].out_path[0] != '\0')
            {
                (void)unlink(m->arms[a].out_path);
            }
            for (uint32_t c = 0u; c < WF_CNT_COPIES; c += 1u)
            {
                if (m->arms[a].copy_paths[c][0] != '\0')
                {
                    (void)unlink(m->arms[a].copy_paths[c]);
                }
            }
        }
        char sub[300];
        (void)snprintf(sub, sizeof(sub), "%s/slot-perf.json", priv_dir);
        (void)unlink(sub);
        (void)snprintf(sub, sizeof(sub), "%s/out", priv_dir);
        (void)rmdir(sub);
        for (uint32_t c = 0u; c < WF_CNT_COPIES; c += 1u)
        {
            (void)snprintf(sub, sizeof(sub), "%s/c%u", priv_dir, c);
            (void)rmdir(sub);
        }
        (void)rmdir(priv_dir);
    }
}

static int wf_cnt_run_self_test(void)
{
    bool ok = true;
    // 1. Orthogonal schedule balance across all four #7195 series sizes
    const uint32_t ks[4] = { 11u, 8u, 6u, 3u };
    const uint32_t ms[4] = { 4u, 4u, 4u, 8u };
    for (uint32_t i = 0u; ok && i < 4u; i += 1u)
    {
        uint32_t per_cell = 0u;
        ok = wf_cnt_verify_schedule_balance(ks[i], ms[i], &per_cell) && per_cell == ms[i] / 4u;
        printf("[self-test] schedule K=%u M=%u (runs/arm=%u, per-(pos,copy)=%u): %s\n",
               ks[i], ms[i], ks[i] * ms[i], per_cell, ok ? "PASS" : "FAIL");
    }

    // 2. Reject invalid / 0x81 group names
    ok = ok && wf_cnt_find_group("L1-icache-load-misses") == NULL && wf_cnt_find_group("0x81") == NULL && wf_cnt_find_group("G5") == NULL;
    printf("[self-test] reject invalid/0x81 group names: %s\n", ok ? "PASS" : "FAIL");

    // 3. Valid G1..G4 JSON parsing
    const char* const g1_ok =
        "{\"counter-value\" : \"46700000.000000\", \"unit\" : \"\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"3500000.000000\", \"unit\" : \"\", \"event\" : \"cycles:k\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"104107000.000000\", \"unit\" : \"\", \"event\" : \"instructions:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"14000000.000000\", \"unit\" : \"\", \"event\" : \"ex_ret_brn:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"120000.000000\", \"unit\" : \"\", \"event\" : \"ex_ret_brn_misp:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"250.000000\", \"unit\" : \"\", \"event\" : \"page-faults\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"250.000000\", \"unit\" : \"\", \"event\" : \"minor-faults\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    const char* const g2_ok =
        "{\"counter-value\" : \"15000.000000\", \"event\" : \"ic_tag_hit_miss.instruction_cache_miss:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"14000.000000\", \"event\" : \"ic_cache_fill_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"1000.000000\", \"event\" : \"ic_cache_fill_sys:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"30000.000000\", \"event\" : \"op_cache_hit_miss.op_cache_miss:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"5000000.000000\", \"event\" : \"op_cache_hit_miss.all_op_cache_accesses:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    const char* const g3_ok =
        "{\"counter-value\" : \"15000.000000\", \"event\" : \"l2_cache_req_stat.ic_access_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"14000.000000\", \"event\" : \"l2_cache_req_stat.ic_hit_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"80000.000000\", \"event\" : \"l2_cache_req_stat.dc_access_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"60000.000000\", \"event\" : \"l2_cache_req_stat.dc_hit_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"21000.000000\", \"event\" : \"l2_cache_req_stat.ic_dc_miss_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    const char* const g4_ok =
        "{\"counter-value\" : \"110000000.000000\", \"event\" : \"cpu/ex_ret_ops/u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"104107000.000000\", \"event\" : \"instructions:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"46700000.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";

    const WfCntPerfResult r1 = wf_cnt_parse_and_validate_perf_json(g1_ok, wf_cnt_find_group("G1"), 99.5);
    const WfCntPerfResult r2 = wf_cnt_parse_and_validate_perf_json(g2_ok, wf_cnt_find_group("G2"), 99.5);
    const WfCntPerfResult r3 = wf_cnt_parse_and_validate_perf_json(g3_ok, wf_cnt_find_group("G3"), 99.5);
    const WfCntPerfResult r4 = wf_cnt_parse_and_validate_perf_json(g4_ok, wf_cnt_find_group("G4"), 99.5);
    ok = ok && r1.ok && r2.ok && r3.ok && r3.l2_diff == 0.0 && r4.ok;
    printf("[self-test] valid G1..G4 JSON parse + L2 exact identity: %s\n", ok ? "PASS" : "FAIL");

    // 4. Planted negative parser faults (MUST ALL BE REJECTED!)
    const char* const f_mux =
        "{\"counter-value\" : \"110000000.000000\", \"event\" : \"ex_ret_ops:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 83.33}\n"
        "{\"counter-value\" : \"104107000.000000\", \"event\" : \"instructions:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"46700000.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    const char* const f_notcnt =
        "{\"counter-value\" : \"<not counted>\", \"event\" : \"ex_ret_ops:u\", \"event-runtime\" : 0, \"pcnt-running\" : 0.00}\n"
        "{\"counter-value\" : \"104107000.000000\", \"event\" : \"instructions:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"46700000.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    const char* const f_zero_rt =
        "{\"counter-value\" : \"110000000.000000\", \"event\" : \"ex_ret_ops:u\", \"event-runtime\" : 0, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"104107000.000000\", \"event\" : \"instructions:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"46700000.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    const char* const f_missing =
        "{\"counter-value\" : \"110000000.000000\", \"event\" : \"ex_ret_ops:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"46700000.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    const char* const f_g1_zerok =
        "{\"counter-value\" : \"46700000.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"0.000000\", \"event\" : \"cycles:k\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"104107000.000000\", \"event\" : \"instructions:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"14000000.000000\", \"event\" : \"ex_ret_brn:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"120000.000000\", \"event\" : \"ex_ret_brn_misp:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"250.000000\", \"event\" : \"page-faults\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"250.000000\", \"event\" : \"minor-faults\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    const char* const f_g3_badl2 =
        "{\"counter-value\" : \"15000.000000\", \"event\" : \"l2_cache_req_stat.ic_access_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"14000.000000\", \"event\" : \"l2_cache_req_stat.ic_hit_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"80000.000000\", \"event\" : \"l2_cache_req_stat.dc_access_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"60000.000000\", \"event\" : \"l2_cache_req_stat.dc_hit_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"25000.000000\", \"event\" : \"l2_cache_req_stat.ic_dc_miss_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    const char* const f_g2_badop =
        "{\"counter-value\" : \"15000.000000\", \"event\" : \"ic_tag_hit_miss.instruction_cache_miss:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"14000.000000\", \"event\" : \"ic_cache_fill_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"1000.000000\", \"event\" : \"ic_cache_fill_sys:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"6000000.000000\", \"event\" : \"op_cache_hit_miss.op_cache_miss:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"5000000.000000\", \"event\" : \"op_cache_hit_miss.all_op_cache_accesses:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";

    const WfCntPerfResult n1 = wf_cnt_parse_and_validate_perf_json(f_mux, wf_cnt_find_group("G4"), 99.5);
    const WfCntPerfResult n2 = wf_cnt_parse_and_validate_perf_json(f_notcnt, wf_cnt_find_group("G4"), 99.5);
    const WfCntPerfResult n3 = wf_cnt_parse_and_validate_perf_json(f_zero_rt, wf_cnt_find_group("G4"), 99.5);
    const WfCntPerfResult n4 = wf_cnt_parse_and_validate_perf_json(f_missing, wf_cnt_find_group("G4"), 99.5);
    const WfCntPerfResult n5 = wf_cnt_parse_and_validate_perf_json(f_g1_zerok, wf_cnt_find_group("G1"), 99.5);
    const WfCntPerfResult n6 = wf_cnt_parse_and_validate_perf_json(f_g3_badl2, wf_cnt_find_group("G3"), 99.5);
    const WfCntPerfResult n7 = wf_cnt_parse_and_validate_perf_json(f_g2_badop, wf_cnt_find_group("G2"), 99.5);
    const bool neg_ok = !n1.ok && !n2.ok && !n3.ok && !n4.ok && !n5.ok && !n6.ok && !n7.ok;
    ok = ok && neg_ok;
    printf("[self-test] 7/7 negative perf-json rejections (mux/notcnt/zero_rt/missing/zero_k/bad_l2/bad_op): %s\n", neg_ok ? "PASS" : "FAIL");
    if (neg_ok)
    {
        printf("  mux=%s | notcnt=%s | zero_rt=%s | missing=%s | zero_k=%s | bad_l2=%s | bad_op=%s\n",
               n1.err, n2.err, n3.err, n4.err, n5.err, n6.err, n7.err);
    }

    // 5. Stack equalization check for mixed no vs cc prefix arms
    WfCntManifest dm;
    memset(&dm, 0, sizeof(dm));
    (void)snprintf(dm.launcher, sizeof(dm.launcher), "none");
    dm.arm_count = 2u;
    (void)snprintf(dm.arms[0].name, sizeof(dm.arms[0].name), "A6");
    (void)snprintf(dm.arms[0].prefix, sizeof(dm.arms[0].prefix), "no");
    (void)snprintf(dm.arms[0].copy_paths[0], sizeof(dm.arms[0].copy_paths[0]), "/dev/shm/wf_cnt_xxxxxx/c0/a00");
    (void)snprintf(dm.arms[0].out_path, sizeof(dm.arms[0].out_path), "/dev/shm/wf_cnt_xxxxxx/out/o00.o");
    (void)snprintf(dm.arms[1].name, sizeof(dm.arms[1].name), "C2");
    (void)snprintf(dm.arms[1].prefix, sizeof(dm.arms[1].prefix), "cc");
    (void)snprintf(dm.arms[1].copy_paths[0], sizeof(dm.arms[1].copy_paths[0]), "/dev/shm/wf_cnt_xxxxxx/c0/a01");
    (void)snprintf(dm.arms[1].out_path, sizeof(dm.arms[1].out_path), "/dev/shm/wf_cnt_xxxxxx/out/o01.o");
    const bool eq_ok = wf_cnt_equalize_all_arms(&dm) &&
                       dm.arms[0].stack_ptrs == dm.arms[1].stack_ptrs &&
                       dm.arms[0].stack_bytes == dm.arms[1].stack_bytes;
    ok = ok && eq_ok;
    printf("[self-test] mixed prefix (no vs cc) stack equalization: A6=(%zu ptrs, %zu B) == C2=(%zu ptrs, %zu B): %s\n",
           dm.arms[0].stack_ptrs, dm.arms[0].stack_bytes, dm.arms[1].stack_ptrs, dm.arms[1].stack_bytes, eq_ok ? "PASS" : "FAIL");
    printf("SELF-TEST OVERALL: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}

int main(int argc, char** argv)
{
    int result = 1;
    bool self_test = false;
    bool dry_run = false;
    bool skip_cpu_check = false;
    const char* manifest_path = NULL;
    const char* group_name = NULL;
    const char* out_dir = NULL;
    const char* work_base = "/dev/shm";
    uint32_t cpu_id = 2u;
    uint32_t cycle_start = 0u;
    uint32_t cycle_count = 0u;
    bool has_cycle_count = false;
    bool args_ok = true;

    for (int i = 1; args_ok && i < argc; i += 1)
    {
        if (strcmp(argv[i], "--self-test") == 0)
        {
            self_test = true;
        }
        else if (strcmp(argv[i], "--dry-run") == 0)
        {
            dry_run = true;
        }
        else if (strcmp(argv[i], "--skip-cpu-check") == 0)
        {
            skip_cpu_check = true;
        }
        else if (strcmp(argv[i], "--manifest") == 0 && i + 1 < argc)
        {
            manifest_path = argv[++i];
        }
        else if (strcmp(argv[i], "--group") == 0 && i + 1 < argc)
        {
            group_name = argv[++i];
        }
        else if (strcmp(argv[i], "--out-dir") == 0 && i + 1 < argc)
        {
            out_dir = argv[++i];
        }
        else if (strcmp(argv[i], "--work-base") == 0 && i + 1 < argc)
        {
            work_base = argv[++i];
        }
        else if (strcmp(argv[i], "--cpu") == 0 && i + 1 < argc)
        {
            args_ok = wf_cnt_parse_u32(argv[++i], &cpu_id);
        }
        else if (strcmp(argv[i], "--cycle-start") == 0 && i + 1 < argc)
        {
            args_ok = wf_cnt_parse_u32(argv[++i], &cycle_start);
        }
        else if (strcmp(argv[i], "--cycle-count") == 0 && i + 1 < argc)
        {
            args_ok = wf_cnt_parse_u32(argv[++i], &cycle_count);
            has_cycle_count = true;
        }
        else
        {
            args_ok = false;
        }
    }

    if (self_test)
    {
        result = wf_cnt_run_self_test();
    }
    else
    {
        const WfCntGroupDef* const grp = wf_cnt_find_group(group_name);
        if (!args_ok || manifest_path == NULL || grp == NULL || out_dir == NULL || (skip_cpu_check && !dry_run))
        {
            fprintf(stderr, "usage: wf_count_driver --self-test | --manifest FILE --group G1|G2|G3|G4 --out-dir DIR [--cpu 2] [--work-base /dev/shm] [--cycle-start 0] [--cycle-count M] [--dry-run [--skip-cpu-check]]\n");
        }
        else
        {
            WfCntManifest m;
            char priv_dir[256];
            priv_dir[0] = '\0';
            uint32_t per_cell = 0u;
            if (!wf_cnt_load_manifest(manifest_path, &m))
            {
                // Error already reported
            }
            else if (!wf_cnt_verify_schedule_balance(m.arm_count, m.cycles, &per_cell))
            {
                fprintf(stderr, "wf_count_driver: schedule K=%u M=%u is not orthogonally balanced\n", m.arm_count, m.cycles);
            }
            else
            {
                if (!has_cycle_count)
                {
                    cycle_count = m.cycles - cycle_start;
                }
                if (cycle_count == 0u || cycle_start + cycle_count > m.cycles)
                {
                    fprintf(stderr, "wf_count_driver: invalid cycle slice [%u, +%u) for M=%u\n", cycle_start, cycle_count, m.cycles);
                }
                else if (!dry_run && !wf_cnt_pin_cpu_and_check_sibling(cpu_id))
                {
                    // Error already reported
                }
                else
                {
                    bool ok = true;
                    // Verify every arm source binary SHA-256 BEFORE staging
                    for (uint32_t a = 0u; ok && a < m.arm_count; a += 1u)
                    {
                        char got[65];
                        if (!wf_cnt_sha256_file(m.arms[a].src_bin, got) || strcmp(got, m.arms[a].expect_bin_sha) != 0)
                        {
                            fprintf(stderr, "wf_count_driver: arm '%s' binary SHA-256 mismatch: got=%s expected=%s\n",
                                    m.arms[a].name, got, m.arms[a].expect_bin_sha);
                            ok = false;
                        }
                    }

                    // Create private staging dir and 4 non-reflink copies per arm
                    if (ok)
                    {
                        char tmpl[256];
                        (void)snprintf(tmpl, sizeof(tmpl), "%s/wf_cnt_XXXXXX", work_base);
                        if (mkdtemp(tmpl) == NULL)
                        {
                            fprintf(stderr, "wf_count_driver: mkdtemp in '%s' failed: %s\n", work_base, strerror(errno));
                            ok = false;
                        }
                        else
                        {
                            (void)snprintf(priv_dir, sizeof(priv_dir), "%s", tmpl);
                            char sub[300];
                            (void)snprintf(sub, sizeof(sub), "%s/out", priv_dir);
                            ok = mkdir(sub, 0755) == 0;
                            for (uint32_t c = 0u; ok && c < WF_CNT_COPIES; c += 1u)
                            {
                                (void)snprintf(sub, sizeof(sub), "%s/c%u", priv_dir, c);
                                ok = mkdir(sub, 0755) == 0;
                            }
                        }
                    }

                    for (uint32_t a = 0u; ok && a < m.arm_count; a += 1u)
                    {
                        (void)snprintf(m.arms[a].out_path, sizeof(m.arms[a].out_path), "%s/out/o%02u.o", priv_dir, a);
                        for (uint32_t c = 0u; ok && c < WF_CNT_COPIES; c += 1u)
                        {
                            (void)snprintf(m.arms[a].copy_paths[c], sizeof(m.arms[a].copy_paths[c]), "%s/c%u/a%02u", priv_dir, c, a);
                            char csha[65];
                            if (!wf_cnt_copy_file_excl(m.arms[a].src_bin, m.arms[a].copy_paths[c], &m.arms[a].copy_devs[c], &m.arms[a].copy_inos[c]) ||
                                !wf_cnt_sha256_file(m.arms[a].copy_paths[c], csha) ||
                                strcmp(csha, m.arms[a].expect_bin_sha) != 0)
                            {
                                fprintf(stderr, "wf_count_driver: copy staging/hash failed for arm %u copy %u\n", a, c);
                                ok = false;
                            }
                        }
                    }

                    // Verify K*4 strictly distinct (dev, ino) across all staged copies
                    for (uint32_t i = 0u; ok && i < m.arm_count * WF_CNT_COPIES; i += 1u)
                    {
                        const uint32_t a1 = i / WF_CNT_COPIES;
                        const uint32_t c1 = i % WF_CNT_COPIES;
                        for (uint32_t j = i + 1u; ok && j < m.arm_count * WF_CNT_COPIES; j += 1u)
                        {
                            const uint32_t a2 = j / WF_CNT_COPIES;
                            const uint32_t c2 = j % WF_CNT_COPIES;
                            if (m.arms[a1].copy_devs[c1] == m.arms[a2].copy_devs[c2] &&
                                m.arms[a1].copy_inos[c1] == m.arms[a2].copy_inos[c2])
                            {
                                fprintf(stderr, "wf_count_driver: duplicate copy inode between (%u,%u) and (%u,%u)\n", a1, c1, a2, c2);
                                ok = false;
                            }
                        }
                    }

                    if (ok)
                    {
                        ok = wf_cnt_equalize_all_arms(&m);
                    }

                    // Output preflight across all K arms (exact object SHA-256 + ELF64 verification)
                    const bool is_direct = strcmp(m.launcher, "none") == 0;
                    for (uint32_t a = 0u; ok && a < m.arm_count; a += 1u)
                    {
                        char* av[WF_CNT_MAX_ARGS + 20u];
                        (void)wf_cnt_build_target_argv(&m, a, 0u, av);
                        struct stat pre_st;
                        if (lstat(m.arms[a].out_path, &pre_st) == 0 || errno != ENOENT)
                        {
                            fprintf(stderr, "wf_count_driver: preflight output '%s' already exists\n", m.arms[a].out_path);
                            ok = false;
                        }
                        else if (!wf_cnt_spawn_wait(av[0], av, m.arms[a].envp, true))
                        {
                            fprintf(stderr, "wf_count_driver: preflight compile failed for arm '%s'\n", m.arms[a].name);
                            ok = false;
                        }
                        else if (is_direct)
                        {
                            char osha[65];
                            if (!wf_cnt_check_elf64_file(m.arms[a].out_path, &m.arms[a].expected_obj_size, &m.arms[a].out_dev, &m.arms[a].out_ino) ||
                                !wf_cnt_sha256_file(m.arms[a].out_path, osha))
                            {
                                fprintf(stderr, "wf_count_driver: preflight bad ELF64 object for arm '%s'\n", m.arms[a].name);
                                ok = false;
                            }
                            else if (strcmp(m.arms[a].expect_obj_sha, "none") != 0 && strcmp(osha, m.arms[a].expect_obj_sha) != 0)
                            {
                                fprintf(stderr, "wf_count_driver: preflight obj SHA mismatch for arm '%s': got=%s expected=%s\n",
                                        m.arms[a].name, osha, m.arms[a].expect_obj_sha);
                                ok = false;
                            }
                            else if (!m.out_existing && unlink(m.arms[a].out_path) != 0)
                            {
                                fprintf(stderr, "wf_count_driver: preflight unlink failed for arm '%s'\n", m.arms[a].name);
                                ok = false;
                            }
                        }
                        else
                        {
                            struct stat post_st;
                            if (lstat(m.arms[a].out_path, &post_st) == 0 || errno != ENOENT)
                            {
                                fprintf(stderr, "wf_count_driver: launcher left stale output '%s'\n", m.arms[a].out_path);
                                ok = false;
                            }
                        }
                    }

                    if (ok && dry_run)
                    {
                        char plan_path[1024];
                        (void)snprintf(plan_path, sizeof(plan_path), "%s/dry-run-%s-%s-%s.txt", out_dir, m.series, m.workload, grp->name);
                        FILE* const pf = fopen(plan_path, "w");
                        if (pf == NULL)
                        {
                            fprintf(stderr, "wf_count_driver: cannot write '%s': %s\n", plan_path, strerror(errno));
                            ok = false;
                        }
                        else
                        {
                            fprintf(pf, "DRY_RUN_PASS series=%s workload=%s group=%s events=%s\n",
                                    m.series, m.workload, grp->name, grp->events_csv);
                            fprintf(pf, "schedule K=%u M=%u cycle_slice=[%u,+%u) total_rounds=%u total_slots=%u copies=%u per_pos_copy=%u out_state=%s\n",
                                    m.arm_count, m.cycles, cycle_start, cycle_count,
                                    cycle_count * m.arm_count, cycle_count * m.arm_count * m.arm_count,
                                    m.copies, per_cell, m.out_existing ? "existing" : "new");
                            fprintf(pf, "staged_distinct_inodes=%u/%u equalized_stack_ptrs=%zu equalized_stack_bytes=%zu\n",
                                    m.arm_count * WF_CNT_COPIES, m.arm_count * WF_CNT_COPIES,
                                    m.arms[0].stack_ptrs, m.arms[0].stack_bytes);
                            for (uint32_t a = 0u; a < m.arm_count; a += 1u)
                            {
                                char* av[WF_CNT_MAX_ARGS + 20u];
                                const uint32_t na = wf_cnt_build_target_argv(&m, a, 0u, av);
                                fprintf(pf, "arm[%02u] name=%s prefix=%s bin_sha=%s obj_sha=%s obj_bytes=%lld stack=%zu/%zu cmd=",
                                        a, m.arms[a].name, m.arms[a].prefix, m.arms[a].expect_bin_sha,
                                        m.arms[a].expect_obj_sha, (long long)m.arms[a].expected_obj_size,
                                        m.arms[a].stack_ptrs, m.arms[a].stack_bytes);
                                for (uint32_t j = 0u; j < na; j += 1u)
                                {
                                    fprintf(pf, "%s%s", j > 0u ? " " : "", av[j]);
                                }
                                fprintf(pf, "\n");
                            }
                            (void)fclose(pf);
                            printf("DRY_RUN PASS: %s (%s %s %s, K=%u M=%u, %u distinct copies, stack=%zu ptrs/%zu B)\n",
                                   plan_path, m.series, m.workload, grp->name, m.arm_count, m.cycles,
                                   m.arm_count * WF_CNT_COPIES, m.arms[0].stack_ptrs, m.arms[0].stack_bytes);
                            result = 0;
                        }
                    }
                    else if (ok && !dry_run)
                    {
                        // Live benchpress execution (ONLY after Astra clears counts; NEVER called on minipc!)
                        char tsv_path[1024];
                        char jsonl_path[1024];
                        char slot_json_path[300];
                        (void)snprintf(tsv_path, sizeof(tsv_path), "%s/raw-slots-%s-%s-%s-c%u-%u.tsv",
                                       out_dir, m.series, m.workload, grp->name, cycle_start, cycle_count);
                        (void)snprintf(jsonl_path, sizeof(jsonl_path), "%s/raw-perf-%s-%s-%s-c%u-%u.jsonl",
                                       out_dir, m.series, m.workload, grp->name, cycle_start, cycle_count);
                        (void)snprintf(slot_json_path, sizeof(slot_json_path), "%s/slot-perf.json", priv_dir);

                        FILE* const tf = fopen(tsv_path, "w");
                        FILE* const jf = fopen(jsonl_path, "w");
                        if (tf == NULL || jf == NULL)
                        {
                            fprintf(stderr, "wf_count_driver: cannot open output logs in '%s'\n", out_dir);
                            if (tf != NULL)
                            {
                                (void)fclose(tf);
                            }
                            if (jf != NULL)
                            {
                                (void)fclose(jf);
                            }
                            ok = false;
                        }
                        else
                        {
                            fprintf(tf, "series\tworkload\tgroup\tcycle\trot\tround\tpos\tcopy\tarm_idx\tarm\tmin_pcnt\tl2_diff");
                            char hdr_copy[512];
                            (void)snprintf(hdr_copy, sizeof(hdr_copy), "%s", grp->events_csv);
                            char* ht = hdr_copy;
                            while (ht != NULL && *ht != '\0')
                            {
                                char* const cm = strchr(ht, ',');
                                if (cm != NULL)
                                {
                                    *cm = '\0';
                                }
                                fprintf(tf, "\t%s", ht);
                                ht = cm != NULL ? cm + 1 : NULL;
                            }
                            fprintf(tf, "\n");

                            for (uint32_t cyc = cycle_start; ok && cyc < cycle_start + cycle_count; cyc += 1u)
                            {
                                for (uint32_t r = 0u; ok && r < m.arm_count; r += 1u)
                                {
                                    const uint32_t round_id = cyc * m.arm_count + r;
                                    const uint32_t copy_id = (cyc + r) % WF_CNT_COPIES;
                                    for (uint32_t p = 0u; ok && p < m.arm_count; p += 1u)
                                    {
                                        const uint32_t arm_idx = (p + m.arm_count - r) % m.arm_count;
                                        WfCntArm* const arm = &m.arms[arm_idx];
                                        char* target_av[WF_CNT_MAX_ARGS + 20u];
                                        const uint32_t tna = wf_cnt_build_target_argv(&m, arm_idx, copy_id, target_av);

                                        // Process 1: uncounted consecutive warmup
                                        ok = wf_cnt_spawn_wait(target_av[0], target_av, arm->envp, true);
                                        if (ok && is_direct)
                                        {
                                            struct stat st1;
                                            if (lstat(arm->out_path, &st1) != 0 || !S_ISREG(st1.st_mode) || st1.st_size != arm->expected_obj_size)
                                            {
                                                fprintf(stderr, "wf_count_driver: warmup output mismatch on slot (%u,%u,%u)\n", cyc, r, p);
                                                ok = false;
                                            }
                                            else if (!m.out_existing && unlink(arm->out_path) != 0)
                                            {
                                                ok = false;
                                            }
                                        }

                                        // Process 2: counted directly via perf stat -j (ZERO shell in counter scope!)
                                        if (ok)
                                        {
                                            (void)unlink(slot_json_path);
                                            char* perf_av[WF_CNT_MAX_ARGS + 32u];
                                            uint32_t pna = 0u;
                                            perf_av[pna++] = (char*)"/usr/bin/perf";
                                            perf_av[pna++] = (char*)"stat";
                                            perf_av[pna++] = (char*)"-j";
                                            perf_av[pna++] = (char*)"-o";
                                            perf_av[pna++] = slot_json_path;
                                            perf_av[pna++] = (char*)"-e";
                                            perf_av[pna++] = (char*)grp->events_csv;
                                            perf_av[pna++] = (char*)"--";
                                            for (uint32_t k = 0u; k < tna; k += 1u)
                                            {
                                                perf_av[pna++] = target_av[k];
                                            }
                                            perf_av[pna] = NULL;
                                            ok = wf_cnt_spawn_wait("/usr/bin/perf", perf_av, arm->envp, true);
                                        }

                                        if (ok && is_direct)
                                        {
                                            struct stat st2;
                                            if (lstat(arm->out_path, &st2) != 0 || !S_ISREG(st2.st_mode) || st2.st_size != arm->expected_obj_size)
                                            {
                                                fprintf(stderr, "wf_count_driver: counted output mismatch on slot (%u,%u,%u)\n", cyc, r, p);
                                                ok = false;
                                            }
                                            else if (!m.out_existing && unlink(arm->out_path) != 0)
                                            {
                                                ok = false;
                                            }
                                        }

                                        if (ok)
                                        {
                                            FILE* const sf = fopen(slot_json_path, "r");
                                            if (sf == NULL)
                                            {
                                                fprintf(stderr, "wf_count_driver: missing perf output '%s'\n", slot_json_path);
                                                ok = false;
                                            }
                                            else
                                            {
                                                char jbuf[16384];
                                                const size_t jlen = fread(jbuf, 1u, sizeof(jbuf) - 1u, sf);
                                                (void)fclose(sf);
                                                jbuf[jlen] = '\0';
                                                fprintf(jf, "# slot cycle=%u rot=%u round=%u pos=%u copy=%u arm=%s\n%s",
                                                        cyc, r, round_id, p, copy_id, arm->name, jbuf);
                                                (void)fflush(jf);
                                                const WfCntPerfResult pr = wf_cnt_parse_and_validate_perf_json(jbuf, grp, 99.5);
                                                if (!pr.ok)
                                                {
                                                    fprintf(stderr, "wf_count_driver: REJECTED slot (c=%u r=%u p=%u arm=%s): %s\n",
                                                            cyc, r, p, arm->name, pr.err);
                                                    ok = false;
                                                }
                                                else
                                                {
                                                    fprintf(tf, "%s\t%s\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%s\t%.2f\t%.0f",
                                                            m.series, m.workload, grp->name, cyc, r, round_id, p, copy_id,
                                                            arm_idx, arm->name, pr.min_pcnt, pr.l2_diff);
                                                    for (uint32_t e = 0u; e < pr.count; e += 1u)
                                                    {
                                                        fprintf(tf, "\t%.0f", pr.ev[e].value);
                                                    }
                                                    fprintf(tf, "\n");
                                                    (void)fflush(tf);
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            (void)fclose(tf);
                            (void)fclose(jf);
                            if (ok)
                            {
                                result = 0;
                            }
                        }
                    }
                    wf_cnt_cleanup_priv(priv_dir, &m);
                }
            }
        }
    }
    return result;
}
