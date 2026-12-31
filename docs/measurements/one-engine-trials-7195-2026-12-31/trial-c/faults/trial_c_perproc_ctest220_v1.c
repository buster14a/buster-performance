// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// Trial C (#7195) auditable C per-process launcher for ctest220 (220 separate compiler processes, NEVER batched).
// Contains ZERO timing or statistics logic: all timing, cycles:u/cycles:k, page faults, --both-orders schedule,
// and CI statistics are executed by unmodified stock `wf_bench --pair --both-orders --core-cycles`.
//
// Unit mapping for genuine independent binary copies:
//   When invoked by `wf_bench --pair --both-orders --copies N --copy-dir DIR`, argv[0] ends with `-<NN>` where
//   `NN` is the 2-digit unit index (`00..15`). With `--copy-bin-dir DIR`, this launcher maps unit `NN` directly to
//   the genuine independent compiler copy `DIR/uNN` (equal path lengths, distinct inodes created before timing).
//   With `--bin PATH` (single-unit verification), it invokes `PATH` directly.
//
// Stack equalization for spawned compiler children:
//   Matches `wf_bench`'s `wfb_pair_stack_footprint` (`argc + envc` pointers and `exec_path + argv + envp` string bytes)
//   using `BUSTER_SWEEP_PAD_*` entries, parameterized by `--target-extra-ptrs` and `--target-extra-bytes` so an arm
//   without `argv[1]="cc"` spawns every compiler child with the exact same initial Linux stack footprint as an arm
//   passing `argv[1]="cc"`.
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

typedef struct TrialCConfig TrialCConfig;
struct TrialCConfig
{
    const char* single_bin;
    const char* copy_bin_dir;
    const char* list_path;
    const char* out_path;
    const char* prefix_word; // e.g. "cc" or NULL
    const char* extra_flag;  // e.g. "-O0" or NULL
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

static bool load_file_list(const char* list_path, char* files[TRIAL_C_MAX_FILES], uint32_t* out_count)
{
    bool ok = false;
    *out_count = 0u;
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
    return ok;
}

// Builds child envp adding pad_ptrs entries whose total bytes equal pad_bytes (including NUL terminators).
// Mirrors wf_bench's wfb_pair_env_setup() stack-footprint equalization for spawned compiler children.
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
        uint64_t next_idx = 0u;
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
            min_bytes += (size_t)snprintf(NULL, 0, "%s%llu=", TRIAL_C_PAD_PREFIX, (unsigned long long)(next_idx + j)) + 1u;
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
                    const int hlen = snprintf(NULL, 0, "%s%llu=", TRIAL_C_PAD_PREFIX, (unsigned long long)(next_idx + j));
                    char* const ent = hlen > 0 ? (char*)malloc((size_t)hlen + fill + 1u) : NULL;
                    if (ent == NULL)
                    {
                        ok = false;
                    }
                    else
                    {
                        (void)snprintf(ent, (size_t)hlen + 1u, "%s%llu=", TRIAL_C_PAD_PREFIX, (unsigned long long)(next_idx + j));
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
            cfg.prefix_word = strcmp(pw, "none") == 0 ? NULL : pw;
        }
        else if (strcmp(argv[i], "--flag") == 0 && i + 1 < argc)
        {
            cfg.extra_flag = argv[++i];
        }
        else if (strcmp(argv[i], "--expect-count") == 0 && i + 1 < argc)
        {
            args_ok = parse_u32(argv[++i], &cfg.expected_count);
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
    char** child_envp = environ;
    char** pads = NULL;
    uint32_t pad_count = 0u;

    if (!args_ok || cfg.list_path == NULL || cfg.out_path == NULL ||
        (cfg.single_bin == NULL && cfg.copy_bin_dir == NULL) ||
        !resolve_unit_binary(argv[0], &cfg, comp_bin, sizeof(comp_bin)))
    {
        fprintf(stderr, "usage: trial_c_perproc_ctest220 (--bin PATH | --copy-bin-dir DIR) --list FILE --out OBJ [--prefix cc] [--flag -O0] [--expect-count 220] [--pad-ptrs N --pad-bytes B] [--verify]\n");
    }
    else if (!load_file_list(cfg.list_path, files, &file_count) || file_count != cfg.expected_count)
    {
        fprintf(stderr, "trial_c_perproc_ctest220: list '%s' count=%u != expected=%u\n", cfg.list_path, file_count, cfg.expected_count);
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
                    fprintf(stderr, "VERIFY_START bin=%s ino=%llu prefix=%s argc=%d stack_ptrs=%zu stack_bytes=%zu expected_procs=%u\n",
                            comp_bin, (unsigned long long)st.st_ino, cfg.prefix_word != NULL ? cfg.prefix_word : "<none>",
                            na, ptrs, bytes, file_count);
                }

                (void)unlink(cfg.out_path);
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
                    else if (ok)
                    {
                        spawned += 1u;
                    }
                }
            }
            (void)unlink(cfg.out_path);
            posix_spawn_file_actions_destroy(&fa);

            if (ok && spawned == file_count)
            {
                if (cfg.verify_only)
                {
                    fprintf(stderr, "VERIFY_DONE spawned_processes=%u (separate, unbatched)\n", spawned);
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
