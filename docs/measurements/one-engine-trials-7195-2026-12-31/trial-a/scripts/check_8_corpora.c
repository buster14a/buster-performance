// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Trial A (#7195): Exact byte-for-byte object hash verifier across all 8 wf_bench corpora.
// Uses src/buster/tools/dev/corpora.h directly so corpus files, working dirs, and flags match wf_bench --corpora verbatim.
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

static bool sha256_one_file(const char* dir, const char* name, char out_hex[65], uint64_t* file_bytes)
{
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    int fd = open(path, O_RDONLY);
    bool ok = fd >= 0;
    struct stat st;
    if (ok && (fstat(fd, &st) != 0 || st.st_size < 0))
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
    if (argc < 5)
    {
        fprintf(stderr, "usage: check_8_corpora INPUTS WORK_DIR EXTRA_FLAG BINARY\n");
        return 2;
    }
    const char* const inputs = argv[1];
    const char* const work = argv[2];
    const char* const extra = argv[3];
    const char* const bin = argv[4];

    char* hdr_items[64];
    uint32_t hdr_count = 0u;
    struct stat st;
    if (stat(wf_corpora_text("%s/headers/gui", inputs), &st) == 0 && S_ISDIR(st.st_mode))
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
        const char* res = ask_line("clang -print-resource-dir 2>/dev/null");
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

    int overall = 0;
    for (uint32_t cid = 0u; cid < WF_CORPORA; cid += 1u)
    {
        const WfCorpus c = wf_corpora_load(&roots, (WfCorpusId)cid);
        char out_dir[PATH_MAX];
        snprintf(out_dir, sizeof(out_dir), "%s/%s", work, c.kind->label);
        (void)mkdir(work, 0755);
        (void)mkdir(out_dir, 0755);
        rm_objs_in(out_dir);

        const bool single = c.units.count == 1u;
        char single_out[PATH_MAX];
        snprintf(single_out, sizeof(single_out), "%s/unit.o", out_dir);

        char** cmd = calloc(c.flags.count + c.units.count + 8u, sizeof(char*));
        uint32_t k = 0u;
        cmd[k++] = (char*)bin;
        if (extra[0] != '\0')
        {
            cmd[k++] = (char*)extra;
        }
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
        cmd[k] = NULL;

        const char* run_cwd = c.directory != NULL ? c.directory : out_dir;
        fflush(NULL);
        pid_t pid = fork();
        if (pid == 0)
        {
            if (chdir(run_cwd) != 0)
            {
                _exit(126);
            }
            execv(bin, cmd);
            _exit(127);
        }
        int status = 0;
        if (pid < 0 || waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
        {
            printf("%s\tFAIL\trc=%d\tunits=%u\tobjs=0\tbytes=0\tsha256=-\n",
                   c.kind->label, WIFEXITED(status) ? WEXITSTATUS(status) : -WTERMSIG(status), c.units.count);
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
            char hex[65] = { 0 };
            uint64_t fsz = 0u;
            if (hok && sha256_one_file(out_dir, names[i], hex, &fsz))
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
        printf("%s\t%s\trc=0\tunits=%u\tobjs=%u\tbytes=%llu\tsha256=%s\n",
               c.kind->label, hok ? "OK" : "OBJ_COUNT_MISMATCH", c.units.count, nobj, (unsigned long long)total_bytes, whole_hex);
        if (!hok)
        {
            overall = 1;
        }
        rm_objs_in(out_dir);
        free(cmd);
    }
    return overall;
}
