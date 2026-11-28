// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// Token-mutation sweep for buster#3601: for each C file named, deletes or duplicates one token at a time and
// compiles each mutant with -c (direct path first, bail log named). Where the direct path compiled the mutant itself
// (exit 0, no bail, no output), the full pipeline (--no-direct) compiles it again; any output or a failing exit there
// is a gap: the direct path compiled a unit the full pipeline diagnoses. Gaps print one line each and keep the mutant
// under OUTDIR/gaps. A first compile killed by a signal (its 10 s alarm) prints a HANG line and keeps the mutant too.
//
// direct_mutants COMPILER OUTDIR JOBS CAP SEED FILE...
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct
{
    uint32_t start;
    uint32_t end;
    uint32_t line;
} Token;

typedef struct
{
    pid_t pid;
    uint32_t phase;
    uint32_t id;
    char path[512];
    char out[512];
    char bails[512];
    char object[512];
    char base[512];
    char dir[512];
    char token[64];
    uint32_t line;
    char op;
} Job;

static bool is_ident(uint8_t c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '$' || c >= 0x80u;
}

static uint32_t lex(const uint8_t* s, uint32_t n, Token* toks, uint32_t cap)
{
    static const char* const punct3[] = { "...", "<<=", ">>=", "%:%:" };
    static const char* const punct2[] = { "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "*=", "/=", "%=", "+=", "-=", "&=", "^=", "|=", "##", "::", "<:", ":>", "<%", "%>", "%:" };
    uint32_t count = 0;
    uint32_t i = 0;
    uint32_t line = 1;
    while (i < n && count < cap)
    {
        const uint8_t c = s[i];
        if (c == '\n') { line += 1; i += 1; continue; }
        if (c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v') { i += 1; continue; }
        if (c == '\\' && i + 1 < n && (s[i + 1] == '\n' || s[i + 1] == '\r')) { i += 1; continue; }
        if (c == '/' && i + 1 < n && s[i + 1] == '/')
        {
            while (i < n && s[i] != '\n') { i += 1; }
            continue;
        }
        if (c == '/' && i + 1 < n && s[i + 1] == '*')
        {
            i += 2;
            while (i + 1 < n && !(s[i] == '*' && s[i + 1] == '/')) { line += s[i] == '\n'; i += 1; }
            i += 2;
            continue;
        }
        const uint32_t start = i;
        if (is_ident(c) && !(c >= '0' && c <= '9'))
        {
            while (i < n && is_ident(s[i])) { i += 1; }
            if (i < n && (s[i] == '"' || s[i] == '\''))
            {
                const uint32_t len = i - start;
                const bool prefix = (len == 1 && (c == 'L' || c == 'u' || c == 'U')) || (len == 2 && c == 'u' && s[start + 1] == '8');
                if (!prefix) { toks[count++] = (Token){ start, i, line }; continue; }
            }
            else
            {
                toks[count++] = (Token){ start, i, line };
                continue;
            }
        }
        if (s[i] == '"' || s[i] == '\'')
        {
            const uint8_t q = s[i];
            i += 1;
            while (i < n && s[i] != q && s[i] != '\n')
            {
                if (s[i] == '\\' && i + 1 < n) { i += 1; }
                i += 1;
            }
            i += i < n && s[i] == q;
            toks[count++] = (Token){ start, i, line };
            continue;
        }
        if ((c >= '0' && c <= '9') || (c == '.' && i + 1 < n && s[i + 1] >= '0' && s[i + 1] <= '9'))
        {
            i += 1;
            while (i < n)
            {
                if ((s[i] == '+' || s[i] == '-') && (s[i - 1] == 'e' || s[i - 1] == 'E' || s[i - 1] == 'p' || s[i - 1] == 'P')) { i += 1; continue; }
                if (s[i] == '\'' && i + 1 < n && is_ident(s[i + 1])) { i += 2; continue; }
                if (!is_ident(s[i]) && s[i] != '.') { break; }
                i += 1;
            }
            toks[count++] = (Token){ start, i, line };
            continue;
        }
        uint32_t len = 1;
        for (uint32_t k = 0; k < sizeof(punct3) / sizeof(punct3[0]) && len == 1; k += 1)
        {
            const uint32_t pl = (uint32_t)strlen(punct3[k]);
            if (i + pl <= n && memcmp(s + i, punct3[k], pl) == 0) { len = pl; }
        }
        for (uint32_t k = 0; k < sizeof(punct2) / sizeof(punct2[0]) && len == 1; k += 1)
        {
            if (i + 2 <= n && memcmp(s + i, punct2[k], 2) == 0) { len = 2; }
        }
        i += len;
        toks[count++] = (Token){ start, i, line };
    }
    return count;
}

static char* read_file(const char* path, uint32_t* length)
{
    FILE* f = fopen(path, "rb");
    char* data = NULL;
    if (f != NULL)
    {
        fseek(f, 0, SEEK_END);
        const long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        data = malloc((size_t)size + 1);
        *length = (uint32_t)fread(data, 1, (size_t)size, f);
        data[*length] = 0;
        fclose(f);
    }
    return data;
}

static bool file_empty(const char* path)
{
    struct stat st;
    return stat(path, &st) != 0 || st.st_size == 0;
}

static pid_t start(const char* compiler, Job* job, bool full)
{
    const pid_t child = fork();
    if (child == 0)
    {
        const int input = open("/dev/null", O_RDONLY);
        const int output = open(job->out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (full) { unsetenv("BUSTER_TEST_DIRECT_BAILS"); }
        else { setenv("BUSTER_TEST_DIRECT_BAILS", job->bails, 1); }
        unsetenv("BUSTER_NO_DIRECT");
        unsetenv("SOURCE_DATE_EPOCH");
        dup2(input, 0);
        dup2(output, 1);
        dup2(output, 2);
        char include[600];
        snprintf(include, sizeof(include), "-I%s", job->dir);
        char* direct_arguments[] = { (char*)compiler, include, (char*)"-c", job->path, (char*)"-o", job->object, NULL };
        char* full_arguments[] = { (char*)compiler, (char*)"--no-direct", include, (char*)"-c", job->path, (char*)"-o", job->object, NULL };
        alarm(10);
        execv(compiler, full ? full_arguments : direct_arguments);
        _exit(127);
    }
    return child;
}

static uint64_t rng_state;

static uint64_t rng(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

int main(int argc, char** argv)
{
    if (argc < 7)
    {
        fprintf(stderr, "usage: direct_mutants COMPILER OUTDIR JOBS CAP SEED FILE...\n");
        return 2;
    }
    const char* compiler = argv[1];
    const char* outdir = argv[2];
    const uint32_t jobs = (uint32_t)atoi(argv[3]);
    const uint32_t cap = (uint32_t)atoi(argv[4]);
    rng_state = (uint64_t)strtoull(argv[5], NULL, 10) * 0x9E3779B97F4A7C15ull + 1u;
    char gaps[512];
    snprintf(gaps, sizeof(gaps), "%s/gaps", outdir);
    mkdir(outdir, 0755);
    mkdir(gaps, 0755);
    Job* slots = calloc(jobs, sizeof(Job));
    uint32_t running = 0;
    uint64_t total = 0;
    uint64_t direct = 0;
    uint64_t gap_count = 0;
    uint32_t next_id = 0;
    for (int fi = 6; fi < argc; fi += 1)
    {
        uint32_t length = 0;
        char* text = read_file(argv[fi], &length);
        if (text == NULL) { continue; }
        Token* toks = malloc(sizeof(Token) * (length + 1));
        const uint32_t count = lex((const uint8_t*)text, length, toks, length + 1);
        // The mutations: 2 * count (delete, duplicate); a sample of CAP where there are more.
        const uint32_t all = 2u * count;
        uint32_t* order = malloc(sizeof(uint32_t) * (all + 1));
        for (uint32_t k = 0; k < all; k += 1) { order[k] = k; }
        for (uint32_t k = all; k > 1; k -= 1)
        {
            const uint32_t j = (uint32_t)(rng() % k);
            const uint32_t t = order[k - 1];
            order[k - 1] = order[j];
            order[j] = t;
        }
        const uint32_t take = all < cap ? all : cap;
        char dir[512];
        snprintf(dir, sizeof(dir), "%s", argv[fi]);
        char* slash = strrchr(dir, '/');
        if (slash != NULL) { *slash = 0; } else { snprintf(dir, sizeof(dir), "."); }
        for (uint32_t m = 0; m < take; m += 1)
        {
            // Wait for a free slot, finishing jobs as they end.
            while (true)
            {
                uint32_t free_slot = jobs;
                for (uint32_t s = 0; s < jobs; s += 1) { if (slots[s].pid == 0) { free_slot = s; break; } }
                if (free_slot < jobs && fi < argc) {
                    Job* job = &slots[free_slot];
                    const uint32_t mut = order[m];
                    const Token t = toks[mut >> 1];
                    job->op = (mut & 1u) ? 'u' : 'd';
                    job->id = next_id++;
                    job->line = t.line;
                    snprintf(job->base, sizeof(job->base), "%s", argv[fi]);
                    snprintf(job->dir, sizeof(job->dir), "%s", dir);
                    const uint32_t tl = t.end - t.start < 60 ? t.end - t.start : 60;
                    memcpy(job->token, text + t.start, tl);
                    job->token[tl] = 0;
                    snprintf(job->path, sizeof(job->path), "%s/m%u.c", outdir, job->id);
                    snprintf(job->out, sizeof(job->out), "%s/m%u.out", outdir, job->id);
                    snprintf(job->bails, sizeof(job->bails), "%s/m%u.bails", outdir, job->id);
                    snprintf(job->object, sizeof(job->object), "%s/m%u.o", outdir, job->id);
                    FILE* f = fopen(job->path, "wb");
                    if (job->op == 'd')
                    {
                        fwrite(text, 1, t.start, f);
                        fputc(' ', f);
                        fwrite(text + t.end, 1, length - t.end, f);
                    }
                    else
                    {
                        fwrite(text, 1, t.end, f);
                        fputc(' ', f);
                        fwrite(text + t.start, 1, length - t.start, f);
                    }
                    fclose(f);
                    unlink(job->bails);
                    job->phase = 1;
                    job->pid = start(compiler, job, false);
                    running += 1;
                    total += 1;
                    break;
                }
                int status = 0;
                const pid_t done = waitpid(-1, &status, 0);
                for (uint32_t s = 0; s < jobs; s += 1)
                {
                    Job* job = &slots[s];
                    if (job->pid != done) { continue; }
                    bool finished = true;
                    if (job->phase == 1)
                    {
                        const bool ok = WIFEXITED(status) && WEXITSTATUS(status) == 0 && file_empty(job->bails) && file_empty(job->out);
                        if (WIFSIGNALED(status))
                        {
                            char kept[600];
                            snprintf(kept, sizeof(kept), "%s/h%u.c", gaps, job->id);
                            link(job->path, kept);
                            printf("HANG m%u %s:%u %s '%s' signal=%d\n", job->id, job->base, job->line, job->op == 'd' ? "delete" : "dup", job->token, WTERMSIG(status));
                            fflush(stdout);
                        }
                        if (ok)
                        {
                            direct += 1;
                            job->phase = 2;
                            job->pid = start(compiler, job, true);
                            finished = false;
                        }
                    }
                    else
                    {
                        const bool clean = WIFEXITED(status) && WEXITSTATUS(status) == 0 && file_empty(job->out);
                        if (!clean)
                        {
                            gap_count += 1;
                            uint32_t ol = 0;
                            char* o = read_file(job->out, &ol);
                            char first[300] = { 0 };
                            if (o != NULL)
                            {
                                uint32_t e = 0;
                                while (e < ol && e < 290 && o[e] != '\n') { e += 1; }
                                memcpy(first, o, e);
                                free(o);
                            }
                            char kept[600];
                            snprintf(kept, sizeof(kept), "%s/m%u.c", gaps, job->id);
                            rename(job->path, kept);
                            printf("GAP m%u %s:%u %s '%s' status=%d | %s\n", job->id, job->base, job->line, job->op == 'd' ? "delete" : "dup", job->token,
                                   WIFEXITED(status) ? WEXITSTATUS(status) : -1, first);
                            fflush(stdout);
                        }
                    }
                    if (finished)
                    {
                        unlink(job->path);
                        unlink(job->out);
                        unlink(job->bails);
                        unlink(job->object);
                        job->pid = 0;
                        running -= 1;
                    }
                    break;
                }
            }
        }
        free(order);
        free(toks);
        free(text);
    }
    while (running > 0)
    {
        int status = 0;
        const pid_t done = waitpid(-1, &status, 0);
        if (done < 0) { break; }
        for (uint32_t s = 0; s < jobs; s += 1)
        {
            Job* job = &slots[s];
            if (job->pid != done) { continue; }
            bool finished = true;
            if (job->phase == 1)
            {
                const bool ok = WIFEXITED(status) && WEXITSTATUS(status) == 0 && file_empty(job->bails) && file_empty(job->out);
                if (WIFSIGNALED(status))
                {
                    char kept[600];
                    snprintf(kept, sizeof(kept), "%s/h%u.c", gaps, job->id);
                    link(job->path, kept);
                    printf("HANG m%u %s:%u %s '%s' signal=%d\n", job->id, job->base, job->line, job->op == 'd' ? "delete" : "dup", job->token, WTERMSIG(status));
                    fflush(stdout);
                }
                if (ok)
                {
                    direct += 1;
                    job->phase = 2;
                    job->pid = start(compiler, job, true);
                    finished = false;
                }
            }
            else
            {
                const bool clean = WIFEXITED(status) && WEXITSTATUS(status) == 0 && file_empty(job->out);
                if (!clean)
                {
                    gap_count += 1;
                    uint32_t ol = 0;
                    char* o = read_file(job->out, &ol);
                    char first[300] = { 0 };
                    if (o != NULL)
                    {
                        uint32_t e = 0;
                        while (e < ol && e < 290 && o[e] != '\n') { e += 1; }
                        memcpy(first, o, e);
                        free(o);
                    }
                    char kept[600];
                    snprintf(kept, sizeof(kept), "%s/m%u.c", gaps, job->id);
                    rename(job->path, kept);
                    printf("GAP m%u %s:%u %s '%s' status=%d | %s\n", job->id, job->base, job->line, job->op == 'd' ? "delete" : "dup", job->token,
                           WIFEXITED(status) ? WEXITSTATUS(status) : -1, first);
                    fflush(stdout);
                }
            }
            if (finished)
            {
                unlink(job->path);
                unlink(job->out);
                unlink(job->bails);
                unlink(job->object);
                job->pid = 0;
                running -= 1;
            }
            break;
        }
    }
    fprintf(stderr, "mutants %llu, compiled by the direct path %llu, gaps %llu\n", (unsigned long long)total, (unsigned long long)direct, (unsigned long long)gap_count);
    return 0;
}
