// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Trial #7195: Exact sweep-flag object, stdout, stderr, and status verifier using src/buster/tools/dev/corpora.h.
// Matches bench_corpora.c:wfb_corpora_side_command argv order verbatim (flags, units, optional -o <label>.o, trailing extra flag).
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "corpora.h"

static char* ask_line(const char* cmd)
{
    char buf[4096] = "";
    FILE* p = popen(cmd, "r");
    size_t n = p != NULL ? fread(buf, 1u, sizeof(buf) - 1u, p) : 0u;
    buf[n] = '\0';
    buf[strcspn(buf, "\n")] = '\0';
    bool ok = p != NULL && pclose(p) == 0;
    return wf_corpora_text("%s", ok ? buf : "");
}

static int cmp_cstr(const void* a, const void* b)
{
    return strcmp(*(const char* const*)a, *(const char* const*)b);
}

static bool label_in_csv(const char* csv, const char* label)
{
    const size_t len = strlen(label);
    bool found = false;
    for (const char* at = csv; !found && *at != '\0'; at += strcspn(at, ",") + (at[strcspn(at, ",")] == ',' ? 1u : 0u))
    {
        found = strcspn(at, ",") == len && strncmp(at, label, len) == 0;
    }
    return found;
}

static bool sha256_path(const char* path, bool require_elf, char out_hex[65], uint64_t* file_bytes)
{
    int fd = open(path, O_RDONLY);
    bool ok = fd >= 0;
    struct stat st;
    if (ok && (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 0))
    {
        ok = false;
    }
    if (ok && require_elf && st.st_size < 64)
    {
        ok = false;
    }
    if (ok)
    {
        const size_t sz = (size_t)st.st_size;
        uint8_t* buf = malloc(sz > 0u ? sz : 1u);
        ok = buf != NULL;
        size_t got = 0u;
        while (ok && got < sz)
        {
            ssize_t r = read(fd, buf + got, sz - got);
            if (r <= 0)
            {
                ok = false;
            }
            else
            {
                got += (size_t)r;
            }
        }
        if (ok && require_elf)
        {
            ok = sz >= 4u && buf[0] == 0x7fu && buf[1] == 'E' && buf[2] == 'L' && buf[3] == 'F';
        }
        if (ok)
        {
            wf_sha256_hex(buf, (uint64_t)sz, out_hex);
            *file_bytes = (uint64_t)sz;
        }
        free(buf);
    }
    if (fd >= 0)
    {
        close(fd);
    }
    return ok;
}

static void rm_objs_in(const char* dir)
{
    DIR* dp = opendir(dir);
    if (dp != NULL)
    {
        struct dirent* de;
        while ((de = readdir(dp)) != NULL)
        {
            size_t len = strlen(de->d_name);
            if (len > 2u && strcmp(de->d_name + len - 2u, ".o") == 0)
            {
                char p[PATH_MAX];
                snprintf(p, sizeof(p), "%s/%s", dir, de->d_name);
                (void)unlink(p);
            }
        }
        closedir(dp);
    }
}

int main(int argc, char** argv)
{
    if (argc < 6)
    {
        fprintf(stderr, "usage: check_sweep_corpora INPUTS WORK_DIR ONLY_CSV EXTRA_FLAG BINARY [CHECK_MACHINE=0|1]\n");
        return 2;
    }
    const char* const inputs = argv[1];
    const char* const work = argv[2];
    const char* const only = argv[3];
    const char* const extra = argv[4];
    char bin_abs[PATH_MAX];
    const char* const bin = realpath(argv[5], bin_abs) != NULL ? bin_abs : argv[5];
    const bool check_machine = argc >= 7 && strcmp(argv[6], "1") == 0;

    char* hdr_items[64];
    uint32_t hdr_count = 0u;
    struct stat st;
    const bool has_frozen_headers = stat(wf_corpora_text("%s/headers/gui", inputs), &st) == 0 && S_ISDIR(st.st_mode);
    if (has_frozen_headers)
    {
        const char* fixed[] = { "-I../../headers/gui/freetype2", "-I../../headers/gui/libpng16", "-isystem", "../../headers/gui", "-isystem", "../../headers/clang", "-isystem", "../../headers/system" };
        for (size_t i = 0u; i < sizeof(fixed) / sizeof(fixed[0]); i += 1u)
        {
            hdr_items[hdr_count++] = (char*)fixed[i];
        }
    }
    else
    {
        char* rest = NULL;
        for (char* f = strtok_r(ask_line("pkg-config --cflags freetype2 2>/dev/null"), " ", &rest); f != NULL && hdr_count < 50u; f = strtok_r(NULL, " ", &rest))
        {
            hdr_items[hdr_count++] = f;
        }
        const char* given = getenv("BUSTER_CLANG_RESOURCE_DIR");
        const char* res = (given != NULL && given[0] != '\0') ? given : ask_line("clang -print-resource-dir 2>/dev/null");
        if (res[0] != '\0')
        {
            hdr_items[hdr_count++] = (char*)"-isystem";
            hdr_items[hdr_count++] = wf_corpora_text("%s/include", res);
        }
        hdr_items[hdr_count++] = (char*)"-isystem";
        hdr_items[hdr_count++] = (char*)"/usr/include/x86_64-linux-gnu";
        hdr_items[hdr_count++] = (char*)"-isystem";
        hdr_items[hdr_count++] = (char*)"/usr/include";
    }

    const WfCorporaRoots roots = {
        .corpus = wf_corpora_text("%s/corpus", inputs),
        .lua = wf_corpora_text("%s/lua/src", inputs),
        .ctest = wf_corpora_text("%s/c-testsuite/tests/single-exec", inputs),
        .rad = wf_corpora_text("%s/raddebugger", inputs),
        .headers = hdr_items,
        .header_count = hdr_count,
    };

    const char* sde = getenv("SOURCE_DATE_EPOCH");
    printf("# check_sweep_corpora frozen_headers=%d extra=%s SOURCE_DATE_EPOCH=%s\n",
           has_frozen_headers ? 1 : 0, extra[0] != '\0' ? extra : "-", sde != NULL ? sde : "<unset>");

    int overall = 0;
    for (uint32_t cid = 0u; cid < WF_CORPORA; cid += 1u)
    {
        const WfCorpus c = wf_corpora_load(&roots, (WfCorpusId)cid);
        if (!label_in_csv(only, c.kind->label))
        {
            continue;
        }

        char in_hash[17] = { 0 };
        const char* wrong = wf_corpora_check(&c, in_hash);
        if (wrong != NULL)
        {
            fprintf(stderr, "corpus check failed for %s: %s\n", c.kind->label, wrong);
            overall = 1;
            continue;
        }
        uint32_t mhdrs = 0u;
        char mhash[17] = "-";
        if (check_machine)
        {
            if (!wf_corpora_machine(&c, "clang", &mhdrs, mhash))
            {
                snprintf(mhash, sizeof(mhash), "err");
            }
        }

        char out_dir[PATH_MAX];
        snprintf(out_dir, sizeof(out_dir), "%s/%s", work, c.kind->label);
        (void)mkdir(work, 0755);
        (void)mkdir(out_dir, 0755);
        if (c.directory != NULL)
        {
            (void)mkdir(c.directory, 0755);
        }
        rm_objs_in(out_dir);

        char stdout_path[PATH_MAX];
        char stderr_path[PATH_MAX];
        snprintf(stdout_path, sizeof(stdout_path), "%s/stdout.log", out_dir);
        snprintf(stderr_path, sizeof(stderr_path), "%s/stderr.log", out_dir);
        (void)unlink(stdout_path);
        (void)unlink(stderr_path);

        const bool single = c.units.count == 1u;
        char single_out[PATH_MAX];
        snprintf(single_out, sizeof(single_out), "%s/%s.o", out_dir, c.kind->label);

        char** cmd = calloc(c.flags.count + c.units.count + 8u, sizeof(char*));
        uint32_t k = 0u;
        cmd[k++] = (char*)bin;
        for (uint32_t i = 0u; i < c.flags.count; i += 1u)
        {
            cmd[k++] = c.flags.items[i];
        }
        for (uint32_t i = 0u; i < c.units.count; i += 1u)
        {
            cmd[k++] = c.units.items[i];
        }
        if (single)
        {
            cmd[k++] = (char*)"-o";
            cmd[k++] = single_out;
        }
        if (extra[0] != '\0')
        {
            cmd[k++] = (char*)extra;
        }
        cmd[k] = NULL;

        const char* run_cwd = c.directory != NULL ? c.directory : out_dir;
        fflush(NULL);
        pid_t pid = fork();
        if (pid == 0)
        {
            int fd_out = open(stdout_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            int fd_err = open(stderr_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd_out < 0 || fd_err < 0 || dup2(fd_out, STDOUT_FILENO) < 0 || dup2(fd_err, STDERR_FILENO) < 0)
            {
                _exit(125);
            }
            close(fd_out);
            close(fd_err);
            if (chdir(run_cwd) != 0)
            {
                _exit(126);
            }
            execv(bin, cmd);
            _exit(127);
        }
        int status = 0;
        const bool ran = pid >= 0 && waitpid(pid, &status, 0) == pid && WIFEXITED(status);
        const int rc = ran ? WEXITSTATUS(status) : (pid >= 0 && WIFSIGNALED(status) ? -WTERMSIG(status) : -1);

        char out_hex[65] = "-";
        char err_hex[65] = "-";
        uint64_t out_bytes = 0u;
        uint64_t err_bytes = 0u;
        (void)sha256_path(stdout_path, false, out_hex, &out_bytes);
        (void)sha256_path(stderr_path, false, err_hex, &err_bytes);

        if (!ran || rc != 0)
        {
            printf("%s\tFAIL\trc=%d\tin=%s\tmhdr=%u:%s\tunits=%u\tobjs=0\tbytes=0\tsha256=-\tout=%llu:%s\terr=%llu:%s\n",
                   c.kind->label, rc, in_hash, mhdrs, mhash, c.units.count,
                   (unsigned long long)out_bytes, out_hex, (unsigned long long)err_bytes, err_hex);
            overall = 1;
            free(cmd);
            continue;
        }

        char* names[2048];
        uint32_t nobj = 0u;
        DIR* dp = opendir(out_dir);
        if (dp != NULL)
        {
            struct dirent* de;
            while ((de = readdir(dp)) != NULL && nobj < 2048u)
            {
                size_t len = strlen(de->d_name);
                if (len > 2u && strcmp(de->d_name + len - 2u, ".o") == 0)
                {
                    names[nobj++] = strdup(de->d_name);
                }
            }
            closedir(dp);
        }
        qsort(names, nobj, sizeof(names[0]), cmp_cstr);
        const size_t mcap = (size_t)(nobj + 1u) * 320u;
        char* manifest = malloc(mcap);
        size_t mused = 0u;
        uint64_t total_bytes = 0u;
        bool hok = (nobj == c.units.count && manifest != NULL);
        for (uint32_t i = 0u; i < nobj; i += 1u)
        {
            char p[PATH_MAX];
            snprintf(p, sizeof(p), "%s/%s", out_dir, names[i]);
            char hex[65] = { 0 };
            uint64_t fsz = 0u;
            if (hok && sha256_path(p, true, hex, &fsz))
            {
                total_bytes += fsz;
                int w = snprintf(manifest + mused, mcap - mused, "%s %s\n", names[i], hex);
                if (w > 0 && (size_t)w < mcap - mused)
                {
                    mused += (size_t)w;
                }
                else
                {
                    hok = false;
                }
            }
            else
            {
                hok = false;
            }
            free(names[i]);
        }
        char whole_hex[65] = "-";
        if (hok)
        {
            wf_sha256_hex((const uint8_t*)manifest, (uint64_t)mused, whole_hex);
        }
        free(manifest);
        printf("%s\t%s\trc=0\tin=%s\tmhdr=%u:%s\tunits=%u\tobjs=%u\tbytes=%llu\tsha256=%s\tout=%llu:%s\terr=%llu:%s\n",
               c.kind->label, hok ? "OK" : "OBJ_INVALID", in_hash, mhdrs, mhash, c.units.count, nobj,
               (unsigned long long)total_bytes, whole_hex,
               (unsigned long long)out_bytes, out_hex, (unsigned long long)err_bytes, err_hex);
        if (!hok)
        {
            overall = 1;
        }
        rm_objs_in(out_dir);
        (void)unlink(stdout_path);
        (void)unlink(stderr_path);
        free(cmd);
    }
    return overall;
}
