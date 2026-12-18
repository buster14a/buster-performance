// Measure exact raw source-file byte spans (including real indentation, whitespace, and comments)
// for FUNC_BODY statements (between ;/{/}) and FILE_SCOPE items across real corpus .c files.
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Vec { uint32_t* d; uint32_t n; uint32_t cap; } Vec;
static void vpush(Vec* v, uint32_t x)
{
    if (v->n >= v->cap)
    {
        v->cap = v->cap ? v->cap * 2u : 4096u;
        v->d = (uint32_t*)realloc(v->d, (size_t)v->cap * sizeof(uint32_t));
    }
    v->d[v->n++] = x;
}

static void scan_file(const char* path, Vec* fb_raw, Vec* fb_nocom, Vec* fs_raw)
{
    FILE* f = fopen(path, "rb");
    if (!f) { return; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); return; }
    uint8_t* buf = (uint8_t*)malloc((size_t)sz + 4u);
    size_t n = fread(buf, 1u, (size_t)sz, f);
    fclose(f);
    buf[n] = 0u;

    int bdepth = 0;
    int pdepth = 0;
    bool in_stmt = false;
    size_t stmt_start = 0u;
    uint32_t stmt_com_bytes = 0u;
    bool in_fs = false;
    size_t fs_start = 0u;

    size_t i = 0u;
    while (i < n)
    {
        uint8_t c = buf[i];
        // Line comment
        if (c == '/' && i + 1u < n && buf[i + 1u] == '/')
        {
            size_t s0 = i;
            i += 2u;
            while (i < n && buf[i] != '\n') { i += 1u; }
            if (in_stmt) { stmt_com_bytes += (uint32_t)(i - s0); }
            continue;
        }
        // Block comment
        if (c == '/' && i + 1u < n && buf[i + 1u] == '*')
        {
            size_t s0 = i;
            i += 2u;
            while (i + 1u < n && !(buf[i] == '*' && buf[i + 1u] == '/')) { i += 1u; }
            if (i + 1u < n) { i += 2u; }
            if (in_stmt) { stmt_com_bytes += (uint32_t)(i - s0); }
            continue;
        }
        // Preprocessor directive line (skip)
        if (c == '#' && (i == 0u || buf[i - 1u] == '\n'))
        {
            size_t s0 = i;
            while (i < n)
            {
                if (buf[i] == '\n' && (i == 0u || buf[i - 1u] != '\\')) { i += 1u; break; }
                i += 1u;
            }
            if (in_stmt) { stmt_com_bytes += (uint32_t)(i - s0); }
            continue;
        }
        // String / char literal
        if (c == '"' || c == '\'')
        {
            if (bdepth > 0 && !in_stmt) { in_stmt = true; stmt_start = i; stmt_com_bytes = 0u; }
            if (bdepth == 0 && !in_fs) { in_fs = true; fs_start = i; }
            uint8_t q = c;
            i += 1u;
            while (i < n)
            {
                if (buf[i] == '\\' && i + 1u < n) { i += 2u; continue; }
                if (buf[i] == q) { i += 1u; break; }
                i += 1u;
            }
            continue;
        }
        if (isspace(c)) { i += 1u; continue; }

        // Active code character
        if (bdepth > 0 && !in_stmt && c != '{' && c != '}')
        {
            in_stmt = true;
            stmt_start = i;
            stmt_com_bytes = 0u;
        }
        if (bdepth == 0 && !in_fs && c != ';')
        {
            in_fs = true;
            fs_start = i;
        }

        if (c == '(') { pdepth += 1; }
        else if (c == ')') { if (pdepth > 0) { pdepth -= 1; } }
        else if (c == '{')
        {
            if (bdepth == 0 && in_fs)
            {
                vpush(fs_raw, (uint32_t)(i - fs_start + 1u));
                in_fs = false;
            }
            else if (bdepth > 0 && in_stmt && pdepth == 0)
            {
                uint32_t raw = (uint32_t)(i - stmt_start + 1u);
                vpush(fb_raw, raw);
                vpush(fb_nocom, raw > stmt_com_bytes ? (raw - stmt_com_bytes) : 1u);
                in_stmt = false;
            }
            bdepth += 1;
        }
        else if (c == '}')
        {
            if (bdepth > 0) { bdepth -= 1; }
            if (bdepth > 0 && in_stmt && pdepth == 0)
            {
                uint32_t raw = (uint32_t)(i - stmt_start + 1u);
                vpush(fb_raw, raw);
                vpush(fb_nocom, raw > stmt_com_bytes ? (raw - stmt_com_bytes) : 1u);
                in_stmt = false;
            }
            if (bdepth == 0) { in_stmt = false; }
        }
        else if (c == ';' && pdepth == 0)
        {
            if (bdepth == 0 && in_fs)
            {
                vpush(fs_raw, (uint32_t)(i - fs_start + 1u));
                in_fs = false;
            }
            else if (bdepth > 0 && in_stmt)
            {
                uint32_t raw = (uint32_t)(i - stmt_start + 1u);
                vpush(fb_raw, raw);
                vpush(fb_nocom, raw > stmt_com_bytes ? (raw - stmt_com_bytes) : 1u);
                in_stmt = false;
            }
        }
        i += 1u;
    }
    free(buf);
}

static int cmp_u32(const void* a, const void* b)
{
    uint32_t x = *(const uint32_t*)a, y = *(const uint32_t*)b;
    return (x > y) - (x < y);
}

static void report(const char* corpus, const char* kind, Vec* v)
{
    if (v->n == 0u) { return; }
    uint64_t b[5] = {0};
    for (uint32_t i = 0u; i < v->n; i += 1u)
    {
        uint32_t x = v->d[i];
        int bi = (x <= 64u) ? 0 : (x <= 128u) ? 1 : (x <= 256u) ? 2 : (x <= 1024u) ? 3 : 4;
        for (int j = bi; j < 4; j += 1) { b[j] += 1u; }
        if (bi == 4) { b[4] += 1u; }
    }
    qsort(v->d, v->n, sizeof(uint32_t), cmp_u32);
    double dn = (double)v->n;
    printf("RAWSRC\t%s\t%s\tn=%u\tle64=%.2f%%\tle128=%.2f%%\tle256=%.2f%%\tle1024=%.2f%%\tgt1024=%.2f%%\tp50=%u\tp90=%u\tp95=%u\tp99=%u\tmax=%u\n",
           corpus, kind, v->n, 100.0 * b[0] / dn, 100.0 * b[1] / dn, 100.0 * b[2] / dn,
           100.0 * b[3] / dn, 100.0 * b[4] / dn,
           v->d[v->n / 2u], v->d[(uint64_t)v->n * 90u / 100u], v->d[(uint64_t)v->n * 95u / 100u],
           v->d[(uint64_t)v->n * 99u / 100u], v->d[v->n - 1u]);
}

int main(int argc, char** argv)
{
    if (argc < 3) { fprintf(stderr, "usage: %s <corpus> <file1> [file2...]\n", argv[0]); return 2; }
    Vec fb_raw = {0}, fb_nocom = {0}, fs_raw = {0};
    for (int i = 2; i < argc; i += 1) { scan_file(argv[i], &fb_raw, &fb_nocom, &fs_raw); }
    report(argv[1], "FUNC_BODY_RAW_WITH_CMT", &fb_raw);
    report(argv[1], "FUNC_BODY_RAW_NOCMT", &fb_nocom);
    report(argv[1], "FILE_SCOPE_HDR_RAW", &fs_raw);
    free(fb_raw.d); free(fb_nocom.d); free(fs_raw.d);
    return 0;
}
