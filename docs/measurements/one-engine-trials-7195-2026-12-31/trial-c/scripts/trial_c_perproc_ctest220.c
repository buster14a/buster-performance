// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// Trial C (#7195) hardened auditable C per-process launcher for ctest220 (220 separate compiler processes, NEVER batched).
// Contains ZERO timing or statistics logic: all timing, cycles:u/cycles:k, page faults, --both-orders schedule,
// and CI statistics are executed by unmodified stock `wf_bench --pair --both-orders --core-cycles`.
//
// Hardened invariants enforced before & during every run:
//   1. Exact file count (--expect-count, default 220), zero duplicate paths/basenames, every file readable regular non-empty.
//   2. Exact SHA-256 content+order digest over all input files (--expect-inputs-sha256) matching pinned ctest220.
//   3. Zero stale output before each spawn (unlink + lstat ENOENT).
//   4. Strictly 1 source file per posix_spawn + wait4; direct compiler exit status == 0.
//   5. Post-spawn verification of regular non-empty ELF64 object (st_size >= 64 and \x7fELF magic) on EVERY unit before unlink.
//   6. Exact child initial Linux stack footprint equalization (--pad-ptrs / --pad-bytes, stripping inherited BUSTER_SWEEP_PAD_*).
//   7. Direct unit-suffix mapping (--copy-bin-dir DIR maps wf_bench-<pid>-<NN> -> DIR/u<NN>) with zero hidden fallback.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <spawn.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

#define TRIAL_C_MAX_FILES 256u
#define TRIAL_C_PAD_PREFIX "BUSTER_SWEEP_PAD_"

// Standalone FIPS 180-4 SHA-256 (zero external library dependency).
typedef struct TrialCSha256 TrialCSha256;
struct TrialCSha256
{
    uint32_t h[8];
    uint64_t total_len;
    uint8_t buf[64];
    uint32_t buf_len;
};

static inline uint32_t sha_rotr(uint32_t x, uint32_t n)
{
    return (x >> n) | (x << (32u - n));
}

static void sha256_block(TrialCSha256* ctx, const uint8_t blk[64])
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
        const uint32_t s0 = sha_rotr(w[i - 15u], 7u) ^ sha_rotr(w[i - 15u], 18u) ^ (w[i - 15u] >> 3);
        const uint32_t s1 = sha_rotr(w[i - 2u], 17u) ^ sha_rotr(w[i - 2u], 19u) ^ (w[i - 2u] >> 10);
        w[i] = w[i - 16u] + s0 + w[i - 7u] + s1;
    }
    uint32_t a = ctx->h[0], b = ctx->h[1], c = ctx->h[2], d = ctx->h[3];
    uint32_t e = ctx->h[4], f = ctx->h[5], g = ctx->h[6], hh = ctx->h[7];
    for (uint32_t i = 0u; i < 64u; i += 1u)
    {
        const uint32_t s1 = sha_rotr(e, 6u) ^ sha_rotr(e, 11u) ^ sha_rotr(e, 25u);
        const uint32_t ch = (e & f) ^ ((~e) & g);
        const uint32_t t1 = hh + s1 + ch + k[i] + w[i];
        const uint32_t s0 = sha_rotr(a, 2u) ^ sha_rotr(a, 13u) ^ sha_rotr(a, 22u);
        const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t t2 = s0 + maj;
        hh = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }
    ctx->h[0] += a; ctx->h[1] += b; ctx->h[2] += c; ctx->h[3] += d;
    ctx->h[4] += e; ctx->h[5] += f; ctx->h[6] += g; ctx->h[7] += hh;
}

static void sha256_init(TrialCSha256* ctx)
{
    ctx->h[0] = 0x6a09e667u; ctx->h[1] = 0xbb67ae85u; ctx->h[2] = 0x3c6ef372u; ctx->h[3] = 0xa54ff53au;
    ctx->h[4] = 0x510e527fu; ctx->h[5] = 0x9b05688cu; ctx->h[6] = 0x1f83d9abu; ctx->h[7] = 0x5be0cd19u;
    ctx->total_len = 0u;
    ctx->buf_len = 0u;
}

static void sha256_update(TrialCSha256* ctx, const uint8_t* data, size_t len)
{
    ctx->total_len += (uint64_t)len;
    size_t pos = 0u;
    if (ctx->buf_len > 0u)
    {
        const size_t take = 64u - ctx->buf_len < len ? 64u - ctx->buf_len : len;
        memcpy(ctx->buf + ctx->buf_len, data, take);
        ctx->buf_len += (uint32_t)take;
        pos += take;
        if (ctx->buf_len == 64u)
        {
            sha256_block(ctx, ctx->buf);
            ctx->buf_len = 0u;
        }
    }
    while (pos + 64u <= len)
    {
        sha256_block(ctx, data + pos);
        pos += 64u;
    }
    if (pos < len)
    {
        const size_t rem = len - pos;
        memcpy(ctx->buf, data + pos, rem);
        ctx->buf_len = (uint32_t)rem;
    }
}

static void sha256_final_hex(TrialCSha256* ctx, char hex_out[65])
{
    const uint64_t bits = ctx->total_len * 8u;
    const uint8_t pad_one = 0x80u;
    sha256_update(ctx, &pad_one, 1u);
    uint8_t zero[64];
    memset(zero, 0, sizeof(zero));
    if (ctx->buf_len > 56u)
    {
        sha256_update(ctx, zero, 64u - ctx->buf_len);
    }
    if (ctx->buf_len < 56u)
    {
        sha256_update(ctx, zero, 56u - ctx->buf_len);
    }
    uint8_t len_be[8];
    for (uint32_t i = 0u; i < 8u; i += 1u)
    {
        len_be[i] = (uint8_t)(bits >> (56u - i * 8u));
    }
    sha256_update(ctx, len_be, 8u);
    static const char hd[] = "0123456789abcdef";
    for (uint32_t i = 0u; i < 8u; i += 1u)
    {
        for (uint32_t j = 0u; j < 8u; j += 1u)
        {
            hex_out[i * 8u + j] = hd[(ctx->h[i] >> (28u - j * 4u)) & 0xfu];
        }
    }
    hex_out[64] = '\0';
}

typedef struct TrialCConfig TrialCConfig;
struct TrialCConfig
{
    const char* single_bin;
    const char* copy_bin_dir;
    const char* list_path;
    const char* out_path;
    const char* prefix_word;
    const char* extra_flag;
    const char* expect_inputs_sha;
    uint32_t expected_count;
    uint32_t pad_extra_ptrs;
    uint32_t pad_extra_bytes;
    bool verify_only;
};

static bool parse_u32(const char* s, uint32_t* out)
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

static bool resolve_unit_binary(const char* argv0, const TrialCConfig* cfg, char* out, size_t cap)
{
    bool ok = false;
    if (cfg->single_bin != NULL)
    {
        const int n = snprintf(out, cap, "%s", cfg->single_bin);
        ok = n > 0 && (size_t)n < cap;
    }
    else if (cfg->copy_bin_dir != NULL && argv0 != NULL)
    {
        const char* const dash = strrchr(argv0, '-');
        uint32_t unit = 0u;
        if (dash != NULL && strlen(dash + 1) == 2u && parse_u32(dash + 1, &unit) && unit < 64u)
        {
            const int n = snprintf(out, cap, "%s/u%02u", cfg->copy_bin_dir, unit);
            ok = n > 0 && (size_t)n < cap;
        }
    }
    return ok;
}

static const char* base_of(const char* p)
{
    const char* const sl = strrchr(p, '/');
    return sl != NULL ? sl + 1 : p;
}

static bool load_and_verify_list(const char* list_path, uint32_t expected_count, const char* expect_sha,
                                 char* files[TRIAL_C_MAX_FILES], uint32_t* out_count, char out_sha[65])
{
    bool ok = false;
    *out_count = 0u;
    out_sha[0] = '\0';
    FILE* const f = fopen(list_path, "r");
    if (f != NULL)
    {
        char line[4096];
        ok = true;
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
            if (*out_count >= TRIAL_C_MAX_FILES)
            {
                fprintf(stderr, "trial_c_perproc_ctest220: list exceeds max %u entries\n", TRIAL_C_MAX_FILES);
                ok = false;
            }
            else
            {
                char* const dup = strdup(line);
                if (dup == NULL)
                {
                    ok = false;
                }
                else
                {
                    files[*out_count] = dup;
                    *out_count += 1u;
                }
            }
        }
        (void)fclose(f);
    }
    if (ok && *out_count != expected_count)
    {
        fprintf(stderr, "trial_c_perproc_ctest220: list '%s' count=%u != expected=%u\n", list_path, *out_count, expected_count);
        ok = false;
    }
    // Enforce strict uniqueness (both full path AND basename) so a duplicate entry can never pass!
    for (uint32_t i = 0u; ok && i < *out_count; i += 1u)
    {
        const char* const bi = base_of(files[i]);
        for (uint32_t j = i + 1u; ok && j < *out_count; j += 1u)
        {
            if (strcmp(files[i], files[j]) == 0 || strcmp(bi, base_of(files[j])) == 0)
            {
                fprintf(stderr, "trial_c_perproc_ctest220: DUPLICATE unit in list at indices %u and %u ('%s')\n", i, j, bi);
                ok = false;
            }
        }
    }
    // Hash exact ordered (basename, size, raw bytes) of all input files
    if (ok)
    {
        TrialCSha256 ctx;
        sha256_init(&ctx);
        uint8_t rbuf[8192];
        for (uint32_t i = 0u; ok && i < *out_count; i += 1u)
        {
            struct stat st;
            if (files[i][0] != '/' || stat(files[i], &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0)
            {
                fprintf(stderr, "trial_c_perproc_ctest220: missing, relative, or empty input '%s'\n", files[i]);
                ok = false;
            }
            else
            {
                char hdr[512];
                const int hn = snprintf(hdr, sizeof(hdr), "%s\t%lld\n", base_of(files[i]), (long long)st.st_size);
                sha256_update(&ctx, (const uint8_t*)hdr, (size_t)hn);
                const int fd = open(files[i], O_RDONLY);
                if (fd < 0)
                {
                    fprintf(stderr, "trial_c_perproc_ctest220: cannot open '%s': %s\n", files[i], strerror(errno));
                    ok = false;
                }
                else
                {
                    ssize_t got = 0;
                    while ((got = read(fd, rbuf, sizeof(rbuf))) > 0)
                    {
                        sha256_update(&ctx, rbuf, (size_t)got);
                    }
                    if (got < 0)
                    {
                        ok = false;
                    }
                    (void)close(fd);
                }
            }
        }
        if (ok)
        {
            sha256_final_hex(&ctx, out_sha);
            if (expect_sha != NULL && strcmp(out_sha, expect_sha) != 0)
            {
                fprintf(stderr, "trial_c_perproc_ctest220: pinned inputs SHA-256 mismatch: got=%s expected=%s\n", out_sha, expect_sha);
                ok = false;
            }
        }
    }
    return ok;
}

static bool build_equalized_env(uint32_t pad_ptrs, uint32_t pad_bytes, char*** out_envp, char*** out_pads, uint32_t* out_pad_count)
{
    bool ok = true;
    *out_envp = environ;
    *out_pads = NULL;
    *out_pad_count = 0u;

    if (pad_ptrs > 0u || pad_bytes > 0u)
    {
        const uint32_t n_pads = pad_ptrs > 0u ? pad_ptrs : 1u;
        size_t base_cnt = 0u;
        const size_t pfx_len = strlen(TRIAL_C_PAD_PREFIX);
        if (environ != NULL)
        {
            for (size_t i = 0u; environ[i] != NULL; i += 1u)
            {
                if (strncmp(environ[i], TRIAL_C_PAD_PREFIX, pfx_len) != 0)
                {
                    base_cnt += 1u;
                }
            }
        }
        size_t min_bytes = 0u;
        for (uint32_t j = 0u; j < n_pads; j += 1u)
        {
            min_bytes += (size_t)snprintf(NULL, 0, "%s%u=", TRIAL_C_PAD_PREFIX, j) + 1u;
        }
        if (pad_bytes < min_bytes)
        {
            fprintf(stderr, "trial_c_perproc_ctest220: pad_bytes=%u < min_bytes=%zu for %u pad vars\n", pad_bytes, min_bytes, n_pads);
            ok = false;
        }
        else
        {
            char** const envp = (char**)calloc(base_cnt + n_pads + 1u, sizeof(char*));
            char** const pads = (char**)calloc(n_pads, sizeof(char*));
            if (envp == NULL || pads == NULL)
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
                    if (strncmp(environ[i], TRIAL_C_PAD_PREFIX, pfx_len) != 0)
                    {
                        envp[oi++] = environ[i];
                    }
                }
                size_t rem = (size_t)pad_bytes - min_bytes;
                for (uint32_t j = 0u; ok && j < n_pads; j += 1u)
                {
                    const size_t fill = (j + 1u == n_pads) ? rem : 0u;
                    rem -= fill;
                    const int hlen = snprintf(NULL, 0, "%s%u=", TRIAL_C_PAD_PREFIX, j);
                    char* const ent = hlen > 0 ? (char*)malloc((size_t)hlen + fill + 1u) : NULL;
                    if (ent == NULL)
                    {
                        ok = false;
                    }
                    else
                    {
                        (void)snprintf(ent, (size_t)hlen + 1u, "%s%u=", TRIAL_C_PAD_PREFIX, j);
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

static void stack_footprint(const char* exec_path, char* const* argv, char* const* envp, size_t* out_ptrs, size_t* out_bytes)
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

static bool verify_elf_object(const char* out_path)
{
    bool ok = false;
    struct stat ost;
    if (lstat(out_path, &ost) == 0 && S_ISREG(ost.st_mode) && ost.st_size >= 64)
    {
        const int fd = open(out_path, O_RDONLY);
        if (fd >= 0)
        {
            uint8_t hdr[4] = { 0, 0, 0, 0 };
            const ssize_t got = read(fd, hdr, 4u);
            (void)close(fd);
            ok = got == 4 && hdr[0] == 0x7fu && hdr[1] == 'E' && hdr[2] == 'L' && hdr[3] == 'F';
        }
    }
    return ok;
}

int main(int argc, char** argv)
{
    int result = 1;
    TrialCConfig cfg;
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
            const char* pw = argv[++i];
            cfg.prefix_word = (strcmp(pw, "no") == 0 || strcmp(pw, "none") == 0) ? NULL : pw;
        }
        else if (strcmp(argv[i], "--flag") == 0 && i + 1 < argc)
        {
            cfg.extra_flag = argv[++i];
        }
        else if (strcmp(argv[i], "--expect-count") == 0 && i + 1 < argc)
        {
            args_ok = parse_u32(argv[++i], &cfg.expected_count);
        }
        else if (strcmp(argv[i], "--expect-inputs-sha256") == 0 && i + 1 < argc)
        {
            cfg.expect_inputs_sha = argv[++i];
            args_ok = strlen(cfg.expect_inputs_sha) == 64u;
        }
        else if (strcmp(argv[i], "--pad-ptrs") == 0 && i + 1 < argc)
        {
            args_ok = parse_u32(argv[++i], &cfg.pad_extra_ptrs);
        }
        else if (strcmp(argv[i], "--pad-bytes") == 0 && i + 1 < argc)
        {
            args_ok = parse_u32(argv[++i], &cfg.pad_extra_bytes);
        }
        else if (strcmp(argv[i], "--verify") == 0)
        {
            cfg.verify_only = true;
        }
        else
        {
            args_ok = false;
        }
    }

    char comp_bin[4096];
    char* files[TRIAL_C_MAX_FILES];
    memset(files, 0, sizeof(files));
    uint32_t file_count = 0u;
    char actual_sha[65];
    char** child_envp = environ;
    char** pads = NULL;
    uint32_t pad_count = 0u;

    if (!args_ok || cfg.list_path == NULL || cfg.out_path == NULL ||
        (cfg.single_bin == NULL && cfg.copy_bin_dir == NULL) ||
        !resolve_unit_binary(argv[0], &cfg, comp_bin, sizeof(comp_bin)))
    {
        fprintf(stderr, "usage: trial_c_perproc_ctest220 (--bin PATH | --copy-bin-dir DIR) --list FILE --out OBJ [--prefix no|cc] [--flag -O0] [--expect-count 220] [--expect-inputs-sha256 HEX] [--pad-ptrs N --pad-bytes B] [--verify]\n");
    }
    else if (!load_and_verify_list(cfg.list_path, cfg.expected_count, cfg.expect_inputs_sha, files, &file_count, actual_sha))
    {
        // Diagnostics already printed by load_and_verify_list
    }
    else if (!build_equalized_env(cfg.pad_extra_ptrs, cfg.pad_extra_bytes, &child_envp, &pads, &pad_count))
    {
        fprintf(stderr, "trial_c_perproc_ctest220: failed building equalized environment\n");
    }
    else
    {
        struct stat st;
        if (stat(comp_bin, &st) != 0 || !S_ISREG(st.st_mode))
        {
            fprintf(stderr, "trial_c_perproc_ctest220: compiler binary '%s' not found\n", comp_bin);
        }
        else
        {
            posix_spawn_file_actions_t fa;
            posix_spawn_file_actions_init(&fa);
            posix_spawn_file_actions_addopen(&fa, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);

            char* child_argv[16];
            uint32_t spawned = 0u;
            bool ok = true;
            for (uint32_t i = 0u; ok && i < file_count; i += 1u)
            {
                int na = 0;
                child_argv[na++] = comp_bin;
                if (cfg.prefix_word != NULL)
                {
                    child_argv[na++] = (char*)cfg.prefix_word;
                }
                child_argv[na++] = (char*)"-w";
                if (cfg.extra_flag != NULL)
                {
                    child_argv[na++] = (char*)cfg.extra_flag;
                }
                child_argv[na++] = (char*)"-c";
                child_argv[na++] = files[i];
                child_argv[na++] = (char*)"-o";
                child_argv[na++] = (char*)cfg.out_path;
                child_argv[na] = NULL;

                if (cfg.verify_only && i == 0u)
                {
                    size_t ptrs = 0u;
                    size_t bytes = 0u;
                    stack_footprint(comp_bin, child_argv, child_envp, &ptrs, &bytes);
                    fprintf(stderr, "VERIFY_START bin=%s ino=%llu prefix=%s argc=%d stack_ptrs=%zu stack_bytes=%zu expected_procs=%u inputs_sha256=%s\n",
                            comp_bin, (unsigned long long)st.st_ino, cfg.prefix_word != NULL ? cfg.prefix_word : "<none>",
                            na, ptrs, bytes, file_count, actual_sha);
                }

                (void)unlink(cfg.out_path);
                struct stat pre_st;
                if (lstat(cfg.out_path, &pre_st) == 0 || errno != ENOENT)
                {
                    fprintf(stderr, "trial_c_perproc_ctest220: stale output '%s' could not be removed before unit %u\n", cfg.out_path, i);
                    ok = false;
                }
                else
                {
                    pid_t pid = 0;
                    const int rc = posix_spawn(&pid, comp_bin, &fa, NULL, child_argv, child_envp);
                    if (rc != 0)
                    {
                        fprintf(stderr, "trial_c_perproc_ctest220: posix_spawn failed at unit %u (%s): %s\n", i, files[i], strerror(rc));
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
                        if (ok && (!WIFEXITED(status) || WEXITSTATUS(status) != 0))
                        {
                            fprintf(stderr, "trial_c_perproc_ctest220: compile failed at unit %u (%s): status=%d\n", i, files[i], status);
                            ok = false;
                        }
                        else if (ok && !verify_elf_object(cfg.out_path))
                        {
                            fprintf(stderr, "trial_c_perproc_ctest220: missing, empty, or non-ELF object after exit 0 at unit %u (%s)\n", i, files[i]);
                            ok = false;
                        }
                        else if (ok)
                        {
                            spawned += 1u;
                        }
                    }
                }
            }
            (void)unlink(cfg.out_path);
            posix_spawn_file_actions_destroy(&fa);

            if (ok && spawned == file_count)
            {
                if (cfg.verify_only)
                {
                    fprintf(stderr, "VERIFY_DONE spawned_processes=%u inputs_sha256=%s (unique, unbatched, verified ELF)\n", spawned, actual_sha);
                }
                result = 0;
            }
        }
    }

    for (uint32_t i = 0u; i < file_count; i += 1u)
    {
        free(files[i]);
    }
    if (pads != NULL)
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
