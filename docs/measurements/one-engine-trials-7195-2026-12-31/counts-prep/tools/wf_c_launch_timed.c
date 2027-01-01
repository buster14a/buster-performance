// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// Trial C (#7195) minimal timed C per-process launcher for ctest220 (220 separate compiler processes, NEVER batched).
// Heavy checks (220-file source content SHA-256s, quadratic duplicate scans, per-object ELF header reads, and full
// 220-object output SHA-256 comparisons against reference objects) live in mandatory non-timed preflight/postflight
// (`wf_c_verify_ctest220.py`) outside `wf_bench` and outside `perf stat`.
//
// Minimal timed-path invariants enforced on EVERY invocation (zero input file prewarming, zero ELF open/read):
//   1. Reads the immutable pinned list file once, verifies exact SHA-256 (--expect-list-sha256, mandatory).
//   2. Linear O(N) / O(N log N) list validation: exact count (--expect-count, default 220), absolute `.c` paths,
//      strict ascending path order, and unique sorted basenames (no quadratic scan).
//   3. Strict binary resolution: exactly one of --bin PATH or --copy-bin-dir DIR; copy-dir requires exact
//      `wf_bench-<8hex>-<NN>` suffix in argv[0] mapping to DIR/u<NN> with zero fallback.
//   4. Explicit equal-length --prefix (exact literal "no" or "cc", required) and zero explicit `-O` flags.
//   5. Exact child initial stack footprint equalization (--pad-ptrs / --pad-bytes, stripping BUSTER_SWEEP_PAD_*).
//   6. Stale-output refusal before each spawn (lstat == ENOENT), unbatched posix_spawn + wait4 (1 file/process),
//      direct compiler exit 0, regular st_size > 0 post-spawn lstat check, and checked unlink.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <spawn.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

#define WF_C_MAX_FILES 256u
#define WF_C_MAX_LIST_BYTES 65536u
#define WF_C_PAD_PREFIX "BUSTER_SWEEP_PAD_"

typedef struct WfCSha256 WfCSha256;
struct WfCSha256
{
    uint32_t h[8];
    uint64_t total_len;
    uint8_t buf[64];
    uint32_t buf_len;
};

static inline uint32_t wf_c_rotr(uint32_t x, uint32_t n)
{
    return (x >> n) | (x << (32u - n));
}

static void wf_c_sha256_block(WfCSha256* ctx, const uint8_t blk[64])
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
        const uint32_t s0 = wf_c_rotr(w[i - 15u], 7u) ^ wf_c_rotr(w[i - 15u], 18u) ^ (w[i - 15u] >> 3);
        const uint32_t s1 = wf_c_rotr(w[i - 2u], 17u) ^ wf_c_rotr(w[i - 2u], 19u) ^ (w[i - 2u] >> 10);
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
        const uint32_t s1 = wf_c_rotr(e, 6u) ^ wf_c_rotr(e, 11u) ^ wf_c_rotr(e, 25u);
        const uint32_t ch = (e & f) ^ ((~e) & g);
        const uint32_t t1 = hh + s1 + ch + k[i] + w[i];
        const uint32_t s0 = wf_c_rotr(a, 2u) ^ wf_c_rotr(a, 13u) ^ wf_c_rotr(a, 22u);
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

static void wf_c_sha256_bytes(const uint8_t* data, size_t len, char hex_out[65])
{
    WfCSha256 ctx;
    ctx.h[0] = 0x6a09e667u;
    ctx.h[1] = 0xbb67ae85u;
    ctx.h[2] = 0x3c6ef372u;
    ctx.h[3] = 0xa54ff53au;
    ctx.h[4] = 0x510e527fu;
    ctx.h[5] = 0x9b05688cu;
    ctx.h[6] = 0x1f83d9abu;
    ctx.h[7] = 0x5be0cd19u;
    ctx.total_len = (uint64_t)len;
    ctx.buf_len = 0u;

    size_t pos = 0u;
    while (pos + 64u <= len)
    {
        wf_c_sha256_block(&ctx, data + pos);
        pos += 64u;
    }
    const size_t rem = len - pos;
    memset(ctx.buf, 0, sizeof(ctx.buf));
    if (rem > 0u)
    {
        memcpy(ctx.buf, data + pos, rem);
    }
    ctx.buf[rem] = 0x80u;
    if (rem >= 56u)
    {
        wf_c_sha256_block(&ctx, ctx.buf);
        memset(ctx.buf, 0, sizeof(ctx.buf));
    }
    const uint64_t bits = ctx.total_len * 8u;
    for (uint32_t i = 0u; i < 8u; i += 1u)
    {
        ctx.buf[56u + i] = (uint8_t)(bits >> (56u - i * 8u));
    }
    wf_c_sha256_block(&ctx, ctx.buf);

    static const char hd[] = "0123456789abcdef";
    for (uint32_t i = 0u; i < 8u; i += 1u)
    {
        for (uint32_t j = 0u; j < 8u; j += 1u)
        {
            hex_out[i * 8u + j] = hd[(ctx.h[i] >> (28u - j * 4u)) & 0xfu];
        }
    }
    hex_out[64] = '\0';
}

typedef struct WfCLaunchCfg WfCLaunchCfg;
struct WfCLaunchCfg
{
    const char* single_bin;
    const char* copy_bin_dir;
    const char* list_path;
    const char* out_path;
    const char* prefix_arg;
    const char* expect_list_sha;
    uint32_t expected_count;
    uint32_t pad_extra_ptrs;
    uint32_t pad_extra_bytes;
    bool keep_last;
    bool verify_mode;
    bool report_rusage;
};

static bool wf_c_parse_u32(const char* s, uint32_t* out)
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

static bool wf_c_is_lower_hex(char ch)
{
    return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
}

static bool wf_c_is_valid_sha256_hex(const char* s)
{
    bool ok = s != NULL && strlen(s) == 64u;
    for (size_t i = 0u; ok && i < 64u; i += 1u)
    {
        ok = wf_c_is_lower_hex(s[i]);
    }
    return ok;
}

static const char* wf_c_base_of(const char* p)
{
    const char* const sl = strrchr(p, '/');
    return sl != NULL ? sl + 1 : p;
}

static int wf_c_cmp_cstr_ptr(const void* a, const void* b)
{
    const char* const sa = *(const char* const*)a;
    const char* const sb = *(const char* const*)b;
    return strcmp(sa, sb);
}

static bool wf_c_resolve_unit_binary(const char* argv0, const WfCLaunchCfg* cfg, char* out, size_t cap)
{
    bool ok = false;
    if (cfg->single_bin != NULL && cfg->copy_bin_dir == NULL)
    {
        if (cfg->single_bin[0] == '/')
        {
            const int n = snprintf(out, cap, "%s", cfg->single_bin);
            ok = n > 0 && (size_t)n < cap;
        }
        else
        {
            fprintf(stderr, "wf_c_launch_timed: --bin must be an absolute path ('%s')\n", cfg->single_bin);
        }
    }
    else if (cfg->copy_bin_dir != NULL && cfg->single_bin == NULL && argv0 != NULL)
    {
        const char* const base = wf_c_base_of(argv0);
        // Exact wf_bench copy format from src/buster/tools/dev/bench.c:1705: "wf_bench-%08x-%02u" (length 20)
        bool fmt_ok = cfg->copy_bin_dir[0] == '/' && strlen(base) == 20u &&
                      strncmp(base, "wf_bench-", 9u) == 0 && base[17] == '-';
        for (size_t i = 9u; fmt_ok && i < 17u; i += 1u)
        {
            fmt_ok = wf_c_is_lower_hex(base[i]);
        }
        uint32_t unit = 0u;
        if (fmt_ok && wf_c_parse_u32(base + 18, &unit) && unit < 64u)
        {
            const int n = snprintf(out, cap, "%s/u%02u", cfg->copy_bin_dir, unit);
            ok = n > 0 && (size_t)n < cap;
        }
        else
        {
            fprintf(stderr, "wf_c_launch_timed: invalid wf_bench unit suffix in argv[0]='%s' (expected wf_bench-<8hex>-<00..63>)\n", argv0);
        }
    }
    return ok;
}

static bool wf_c_load_pinned_list(const char* list_path, uint32_t expected_count, const char* expect_list_sha,
                                  char* buf_out, char* files[WF_C_MAX_FILES], uint32_t* out_count, char out_sha[65])
{
    bool ok = false;
    *out_count = 0u;
    out_sha[0] = '\0';

    if (list_path[0] != '/')
    {
        fprintf(stderr, "wf_c_launch_timed: --list must be an absolute path ('%s')\n", list_path);
    }
    else
    {
        struct stat st;
        if (stat(list_path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
            (uint64_t)st.st_size >= (uint64_t)WF_C_MAX_LIST_BYTES)
        {
            fprintf(stderr, "wf_c_launch_timed: unreadable or oversized pinned list '%s'\n", list_path);
        }
        else
        {
            const int fd = open(list_path, O_RDONLY | O_CLOEXEC);
            if (fd < 0)
            {
                fprintf(stderr, "wf_c_launch_timed: cannot open list '%s': %s\n", list_path, strerror(errno));
            }
            else
            {
                const size_t want = (size_t)st.st_size;
                size_t got_total = 0u;
                bool read_ok = true;
                while (read_ok && got_total < want)
                {
                    const ssize_t n = read(fd, buf_out + got_total, want - got_total);
                    if (n < 0 && errno == EINTR)
                    {
                        continue;
                    }
                    if (n <= 0)
                    {
                        read_ok = false;
                    }
                    else
                    {
                        got_total += (size_t)n;
                    }
                }
                uint8_t extra = 0u;
                const ssize_t tail = read_ok ? read(fd, &extra, 1u) : -1;
                (void)close(fd);
                if (!read_ok || got_total != want || tail != 0)
                {
                    fprintf(stderr, "wf_c_launch_timed: pinned list '%s' changed during read\n", list_path);
                }
                else
                {
                    buf_out[want] = '\0';
                    wf_c_sha256_bytes((const uint8_t*)buf_out, want, out_sha);
                    if (strcmp(out_sha, expect_list_sha) != 0)
                    {
                        fprintf(stderr, "wf_c_launch_timed: pinned list SHA-256 mismatch: got=%s expected=%s\n", out_sha, expect_list_sha);
                    }
                    else
                    {
                        ok = true;
                        char* cur = buf_out;
                        char* const end = buf_out + want;
                        while (ok && cur < end)
                        {
                            char* nl = (char*)memchr(cur, '\n', (size_t)(end - cur));
                            char* const line_end = nl != NULL ? nl : end;
                            if (line_end > cur && line_end[-1] == '\r')
                            {
                                line_end[-1] = '\0';
                            }
                            if (nl != NULL)
                            {
                                *nl = '\0';
                            }
                            const size_t len = strlen(cur);
                            if (len == 0u)
                            {
                                fprintf(stderr, "wf_c_launch_timed: empty line in pinned list '%s'\n", list_path);
                                ok = false;
                            }
                            else if (*out_count >= WF_C_MAX_FILES)
                            {
                                fprintf(stderr, "wf_c_launch_timed: list exceeds max %u entries\n", WF_C_MAX_FILES);
                                ok = false;
                            }
                            else if (cur[0] != '/' || len < 3u || strcmp(cur + len - 2u, ".c") != 0)
                            {
                                fprintf(stderr, "wf_c_launch_timed: entry %u '%s' is not an absolute .c path\n", *out_count, cur);
                                ok = false;
                            }
                            else if (*out_count > 0u && strcmp(files[*out_count - 1u], cur) >= 0)
                            {
                                fprintf(stderr, "wf_c_launch_timed: duplicate or unsorted list entry at index %u ('%s' after '%s')\n",
                                        *out_count, cur, files[*out_count - 1u]);
                                ok = false;
                            }
                            else
                            {
                                files[*out_count] = cur;
                                *out_count += 1u;
                            }
                            cur = nl != NULL ? nl + 1 : end;
                        }
                        if (ok && *out_count != expected_count)
                        {
                            fprintf(stderr, "wf_c_launch_timed: list count=%u != expected=%u\n", *out_count, expected_count);
                            ok = false;
                        }
                        if (ok)
                        {
                            // O(N log N) unique-basename check (no quadratic loop)
                            const char* bases[WF_C_MAX_FILES];
                            for (uint32_t i = 0u; i < *out_count; i += 1u)
                            {
                                bases[i] = wf_c_base_of(files[i]);
                            }
                            qsort(bases, *out_count, sizeof(bases[0]), wf_c_cmp_cstr_ptr);
                            for (uint32_t i = 1u; ok && i < *out_count; i += 1u)
                            {
                                if (strcmp(bases[i - 1u], bases[i]) == 0)
                                {
                                    fprintf(stderr, "wf_c_launch_timed: duplicate basename '%s' in pinned list\n", bases[i]);
                                    ok = false;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return ok;
}

static bool wf_c_build_equalized_env(uint32_t pad_ptrs, uint32_t pad_bytes, char*** out_envp, char*** out_pads, uint32_t* out_pad_count)
{
    bool ok = true;
    *out_envp = environ;
    *out_pads = NULL;
    *out_pad_count = 0u;

    const size_t pfx_len = strlen(WF_C_PAD_PREFIX);
    size_t base_cnt = 0u;
    bool has_inherited_pad = false;
    if (environ != NULL)
    {
        for (size_t i = 0u; environ[i] != NULL; i += 1u)
        {
            if (strncmp(environ[i], WF_C_PAD_PREFIX, pfx_len) == 0)
            {
                has_inherited_pad = true;
            }
            else
            {
                base_cnt += 1u;
            }
        }
    }

    const uint32_t n_pads = (pad_ptrs > 0u || pad_bytes > 0u) ? (pad_ptrs > 0u ? pad_ptrs : 1u) : 0u;
    if (n_pads > 0u || has_inherited_pad)
    {
        size_t min_bytes = 0u;
        for (uint32_t j = 0u; j < n_pads; j += 1u)
        {
            min_bytes += (size_t)snprintf(NULL, 0, "%s%u=", WF_C_PAD_PREFIX, j) + 1u;
        }
        if (n_pads > 0u && pad_bytes < min_bytes)
        {
            fprintf(stderr, "wf_c_launch_timed: pad_bytes=%u < min_bytes=%zu for %u pad vars\n", pad_bytes, min_bytes, n_pads);
            ok = false;
        }
        else
        {
            char** const envp = (char**)calloc(base_cnt + n_pads + 1u, sizeof(char*));
            char** const pads = n_pads > 0u ? (char**)calloc(n_pads, sizeof(char*)) : NULL;
            if (envp == NULL || (n_pads > 0u && pads == NULL))
            {
                free(envp);
                free(pads);
                ok = false;
            }
            else
            {
                size_t oi = 0u;
                for (size_t i = 0u; environ != NULL && environ[i] != NULL; i += 1u)
                {
                    if (strncmp(environ[i], WF_C_PAD_PREFIX, pfx_len) != 0)
                    {
                        envp[oi++] = environ[i];
                    }
                }
                size_t rem = n_pads > 0u ? (size_t)pad_bytes - min_bytes : 0u;
                for (uint32_t j = 0u; ok && j < n_pads; j += 1u)
                {
                    const size_t fill = (j + 1u == n_pads) ? rem : 0u;
                    rem -= fill;
                    const int hlen = snprintf(NULL, 0, "%s%u=", WF_C_PAD_PREFIX, j);
                    char* const ent = hlen > 0 ? (char*)malloc((size_t)hlen + fill + 1u) : NULL;
                    if (ent == NULL)
                    {
                        ok = false;
                    }
                    else
                    {
                        (void)snprintf(ent, (size_t)hlen + 1u, "%s%u=", WF_C_PAD_PREFIX, j);
                        if (fill > 0u)
                        {
                            memset(ent + hlen, 'x', fill);
                        }
                        ent[(size_t)hlen + fill] = '\0';
                        pads[j] = ent;
                        envp[oi++] = ent;
                    }
                }
                envp[oi] = NULL;
                if (ok)
                {
                    *out_envp = envp;
                    *out_pads = pads;
                    *out_pad_count = n_pads;
                }
                else
                {
                    for (uint32_t j = 0u; j < n_pads; j += 1u)
                    {
                        free(pads[j]);
                    }
                    free(pads);
                    free(envp);
                }
            }
        }
    }
    return ok;
}

static void wf_c_stack_footprint(const char* exec_path, char* const* argv, char* const* envp, size_t* out_ptrs, size_t* out_bytes)
{
    size_t ptrs = 0u;
    size_t bytes = strlen(exec_path) + 1u;
    for (size_t i = 0u; argv[i] != NULL; i += 1u)
    {
        ptrs += 1u;
        bytes += strlen(argv[i]) + 1u;
    }
    for (size_t i = 0u; envp != NULL && envp[i] != NULL; i += 1u)
    {
        ptrs += 1u;
        bytes += strlen(envp[i]) + 1u;
    }
    *out_ptrs = ptrs;
    *out_bytes = bytes;
}

int main(int argc, char** argv)
{
    int result = 1;
    WfCLaunchCfg cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.expected_count = 220u;

    bool args_ok = true;
    for (int i = 1; args_ok && i < argc; i += 1)
    {
        if (strcmp(argv[i], "--bin") == 0 && i + 1 < argc)
        {
            cfg.single_bin = argv[++i];
        }
        else if (strcmp(argv[i], "--copy-bin-dir") == 0 && i + 1 < argc)
        {
            cfg.copy_bin_dir = argv[++i];
        }
        else if (strcmp(argv[i], "--list") == 0 && i + 1 < argc)
        {
            cfg.list_path = argv[++i];
        }
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc)
        {
            cfg.out_path = argv[++i];
        }
        else if (strcmp(argv[i], "--prefix") == 0 && i + 1 < argc)
        {
            cfg.prefix_arg = argv[++i];
            args_ok = strcmp(cfg.prefix_arg, "no") == 0 || strcmp(cfg.prefix_arg, "cc") == 0;
        }
        else if (strcmp(argv[i], "--expect-count") == 0 && i + 1 < argc)
        {
            args_ok = wf_c_parse_u32(argv[++i], &cfg.expected_count) && cfg.expected_count > 0u && cfg.expected_count <= WF_C_MAX_FILES;
        }
        else if (strcmp(argv[i], "--expect-list-sha256") == 0 && i + 1 < argc)
        {
            cfg.expect_list_sha = argv[++i];
            args_ok = wf_c_is_valid_sha256_hex(cfg.expect_list_sha);
        }
        else if (strcmp(argv[i], "--pad-ptrs") == 0 && i + 1 < argc)
        {
            args_ok = wf_c_parse_u32(argv[++i], &cfg.pad_extra_ptrs);
        }
        else if (strcmp(argv[i], "--pad-bytes") == 0 && i + 1 < argc)
        {
            args_ok = wf_c_parse_u32(argv[++i], &cfg.pad_extra_bytes);
        }
        else if (strcmp(argv[i], "--keep-last") == 0)
        {
            cfg.keep_last = true;
        }
        else if (strcmp(argv[i], "--verify") == 0)
        {
            cfg.verify_mode = true;
        }
        else if (strcmp(argv[i], "--report-rusage") == 0)
        {
            cfg.report_rusage = true;
        }
        else
        {
            args_ok = false;
        }
    }

    char comp_bin[4096];
    char* list_buf = NULL;
    char* files[WF_C_MAX_FILES];
    memset(files, 0, sizeof(files));
    uint32_t file_count = 0u;
    char actual_list_sha[65];
    char** child_envp = environ;
    char** pads = NULL;
    uint32_t pad_count = 0u;

    const bool mode_xor = (cfg.single_bin != NULL) != (cfg.copy_bin_dir != NULL);
    if (!args_ok || !mode_xor || cfg.list_path == NULL || cfg.out_path == NULL || cfg.out_path[0] != '/' ||
        cfg.prefix_arg == NULL || cfg.expect_list_sha == NULL ||
        !wf_c_resolve_unit_binary(argv[0], &cfg, comp_bin, sizeof(comp_bin)))
    {
        fprintf(stderr, "usage: wf_c_launch_timed (--bin ABS_PATH | --copy-bin-dir ABS_DIR) --list ABS_FILE --expect-list-sha256 HEX64 --out ABS_OBJ --prefix (no|cc) [--expect-count 220] [--pad-ptrs N --pad-bytes B] [--verify] [--report-rusage]\n");
    }
    else
    {
        list_buf = (char*)malloc(WF_C_MAX_LIST_BYTES);
        if (list_buf == NULL)
        {
            fprintf(stderr, "wf_c_launch_timed: out of memory\n");
        }
        else if (!wf_c_load_pinned_list(cfg.list_path, cfg.expected_count, cfg.expect_list_sha, list_buf, files, &file_count, actual_list_sha))
        {
            // Diagnostics already printed
        }
        else if (!wf_c_build_equalized_env(cfg.pad_extra_ptrs, cfg.pad_extra_bytes, &child_envp, &pads, &pad_count))
        {
            fprintf(stderr, "wf_c_launch_timed: failed building equalized environment\n");
        }
        else
        {
            struct stat bin_st;
            struct stat pre0_st;
            if (stat(comp_bin, &bin_st) != 0 || !S_ISREG(bin_st.st_mode) || (bin_st.st_mode & 0111) == 0)
            {
                fprintf(stderr, "wf_c_launch_timed: compiler binary '%s' missing or not executable\n", comp_bin);
            }
            else if (lstat(cfg.out_path, &pre0_st) == 0 || errno != ENOENT)
            {
                fprintf(stderr, "wf_c_launch_timed: refusing pre-existing stale output '%s'\n", cfg.out_path);
            }
            else
            {
                const char* const pfx_word = strcmp(cfg.prefix_arg, "cc") == 0 ? "cc" : NULL;
                posix_spawn_file_actions_t fa;
                posix_spawn_file_actions_init(&fa);
                posix_spawn_file_actions_addopen(&fa, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);

                char* child_argv[12];
                uint32_t spawned = 0u;
                bool ok = true;
                for (uint32_t i = 0u; ok && i < file_count; i += 1u)
                {
                    int na = 0;
                    child_argv[na++] = comp_bin;
                    if (pfx_word != NULL)
                    {
                        child_argv[na++] = (char*)pfx_word;
                    }
                    child_argv[na++] = (char*)"-w";
                    child_argv[na++] = (char*)"-c";
                    child_argv[na++] = files[i];
                    child_argv[na++] = (char*)"-o";
                    child_argv[na++] = (char*)cfg.out_path;
                    child_argv[na] = NULL;

                    if (cfg.verify_mode && i == 0u)
                    {
                        size_t ptrs = 0u;
                        size_t bytes = 0u;
                        wf_c_stack_footprint(comp_bin, child_argv, child_envp, &ptrs, &bytes);
                        fprintf(stderr, "VERIFY_START bin=%s ino=%llu prefix=%s argc=%d stack_ptrs=%zu stack_bytes=%zu expected_procs=%u list_sha256=%s\n",
                                comp_bin, (unsigned long long)bin_st.st_ino, cfg.prefix_arg,
                                na, ptrs, bytes, file_count, actual_list_sha);
                    }

                    struct stat pre_st;
                    if (lstat(cfg.out_path, &pre_st) == 0 || errno != ENOENT)
                    {
                        fprintf(stderr, "wf_c_launch_timed: stale output '%s' present before unit %u\n", cfg.out_path, i);
                        ok = false;
                    }
                    else
                    {
                        pid_t pid = 0;
                        const int rc = posix_spawn(&pid, comp_bin, &fa, NULL, child_argv, child_envp);
                        if (rc != 0)
                        {
                            fprintf(stderr, "wf_c_launch_timed: posix_spawn failed at unit %u (%s): %s\n", i, files[i], strerror(rc));
                            ok = false;
                        }
                        else
                        {
                            int status = 0;
                            while (wait4(pid, &status, 0, NULL) < 0)
                            {
                                if (errno != EINTR)
                                {
                                    ok = false;
                                    break;
                                }
                            }
                            struct stat post_st;
                            if (ok && (!WIFEXITED(status) || WEXITSTATUS(status) != 0))
                            {
                                fprintf(stderr, "wf_c_launch_timed: compile failed at unit %u (%s): status=%d\n", i, files[i], status);
                                ok = false;
                            }
                            else if (ok && (lstat(cfg.out_path, &post_st) != 0 || !S_ISREG(post_st.st_mode) || post_st.st_size <= 0))
                            {
                                fprintf(stderr, "wf_c_launch_timed: missing, non-regular, or empty object after exit 0 at unit %u (%s)\n", i, files[i]);
                                ok = false;
                            }
                            else if (ok && (!cfg.keep_last || i + 1u < file_count) && unlink(cfg.out_path) != 0)
                            {
                                fprintf(stderr, "wf_c_launch_timed: unlink failed after unit %u (%s): %s\n", i, files[i], strerror(errno));
                                ok = false;
                            }
                            else if (ok)
                            {
                                spawned += 1u;
                            }
                        }
                    }
                }
                posix_spawn_file_actions_destroy(&fa);

                if (ok && spawned == file_count)
                {
                    if (cfg.verify_mode)
                    {
                        fprintf(stderr, "VERIFY_DONE spawned_processes=%u list_sha256=%s\n", spawned, actual_list_sha);
                    }
                    if (cfg.report_rusage)
                    {
                        struct rusage ru_self;
                        struct rusage ru_child;
                        memset(&ru_self, 0, sizeof(ru_self));
                        memset(&ru_child, 0, sizeof(ru_child));
                        (void)getrusage(RUSAGE_SELF, &ru_self);
                        (void)getrusage(RUSAGE_CHILDREN, &ru_child);
                        const long tot_minflt = ru_self.ru_minflt + ru_child.ru_minflt;
                        const long tot_majflt = ru_self.ru_majflt + ru_child.ru_majflt;
                        fprintf(stderr, "RUSAGE self_minflt=%ld self_majflt=%ld child_minflt=%ld child_majflt=%ld total_minflt=%ld total_majflt=%ld self_per_file=%.3f child_per_file=%.3f total_per_file=%.3f\n",
                                ru_self.ru_minflt, ru_self.ru_majflt, ru_child.ru_minflt, ru_child.ru_majflt,
                                tot_minflt, tot_majflt,
                                (double)ru_self.ru_minflt / (double)file_count,
                                (double)ru_child.ru_minflt / (double)file_count,
                                (double)tot_minflt / (double)file_count);
                    }
                    result = 0;
                }
            }
        }
    }

    free(list_buf);
    if (child_envp != environ)
    {
        for (uint32_t j = 0u; j < pad_count; j += 1u)
        {
            free(pads[j]);
        }
        free(pads);
        free(child_envp);
    }
    return result;
}
