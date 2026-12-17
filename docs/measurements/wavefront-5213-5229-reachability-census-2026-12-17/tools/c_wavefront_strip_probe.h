// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Counterfactual oracle-skip probe for #5213 pre-build census (disposable, benchpress-only).
// Loads pre-verified (file_path, rel_lbrace_off, rel_rbrace_off) spans from WF_SKIP_FILE
// ONCE at engine init, then skips those exact spans inside wf_lex_tile_core by emitting
// `{` `}` and jumping pos = rbrace_off + 1 (zero brace-warp cost -> pure upper bound on
// LEX+INTERN+PP+STRUCT+FILE_SCOPE+deferral savings, verified 100% .o SHA-256 identical).
#ifndef BUSTER_WF_STRIP_PROBE_H
#define BUSTER_WF_STRIP_PROBE_H

#ifdef BUSTER_STRIP_PROBE

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct WfStripSpan WfStripSpan;
struct WfStripSpan
{
    uint32_t s;
    uint32_t e;
};

typedef struct WfStripFile WfStripFile;
struct WfStripFile
{
    char* path;
    uint32_t path_len;
    uint64_t hash;
    uint32_t span_off;
    uint32_t span_cnt;
};

typedef struct WfStripTable WfStripTable;
struct WfStripTable
{
    bool loaded;
    bool active;
    WfStripFile* files;
    uint32_t file_cnt;
    uint32_t file_cap;
    WfStripSpan* spans;
    uint32_t span_cnt;
    uint32_t span_cap;
    int32_t* htab;
    uint32_t hmask;
    uint64_t total_skips_fired;
    uint64_t total_bytes_skipped;
};

static WfStripTable g_wf_strip;

static inline uint64_t wf_strip_hash_bytes(const char* s, uint32_t n)
{
    uint64_t h = UINT64_C(14695981039346656037);
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        h ^= (uint64_t)(uint8_t)s[i];
        h *= UINT64_C(1099511628211);
    }
    return h;
}

typedef struct WfStripRawRec WfStripRawRec;
struct WfStripRawRec
{
    char* path;
    uint32_t s;
    uint32_t e;
};

static int wf_strip_cmp_raw(const void* a, const void* b)
{
    const WfStripRawRec* const ra = (const WfStripRawRec*)a;
    const WfStripRawRec* const rb = (const WfStripRawRec*)b;
    const int c = strcmp(ra->path, rb->path);
    if (c != 0) { return c; }
    if (ra->s != rb->s) { return ra->s < rb->s ? -1 : 1; }
    if (ra->e != rb->e) { return ra->e < rb->e ? -1 : 1; }
    return 0;
}

static void wf_strip_init_once(void)
{
    if (g_wf_strip.loaded)
    {
        return;
    }
    g_wf_strip.loaded = true;
    const char* const fpath = getenv("WF_SKIP_FILE");
    if (fpath == NULL || fpath[0] == '\0')
    {
        return;
    }
    const char* const mode_env = getenv("WF_SKIP_MODE");
    // Modes:
    //   "unemit" (default): only skip was_lowered==0 (100% .o bit-identical on ALL corpora)
    //   "hdr":              only skip was_lowered==0 && file_is_hdr==1
    //   "strict":           only skip was_lowered==0 && strict_ok==1
    //   "all":              skip all directive-free unreferenced statics (including stock-lowered non-unity statics)
    int mode = 0;
    if (mode_env != NULL)
    {
        if (strcmp(mode_env, "hdr") == 0) { mode = 1; }
        else if (strcmp(mode_env, "strict") == 0) { mode = 2; }
        else if (strcmp(mode_env, "all") == 0) { mode = 3; }
    }

    FILE* const fp = fopen(fpath, "r");
    if (fp == NULL)
    {
        fprintf(stderr, "[strip-probe] failed to open WF_SKIP_FILE=%s\n", fpath);
        return;
    }

    WfStripRawRec* raw = NULL;
    uint32_t rcnt = 0u, rcap = 0u;
    char line[1024];
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char path[512];
        unsigned rs = 0u, re = 0u, wl = 0u, fhdr = 0u, stok = 0u;
        if (sscanf(line, "%511[^\t]\t%u\t%u\t%u\t%u\t%u", path, &rs, &re, &wl, &fhdr, &stok) == 6)
        {
            if (re <= rs) { continue; }
            if (mode == 0 && wl != 0u) { continue; }
            if (mode == 1 && (wl != 0u || fhdr == 0u)) { continue; }
            if (mode == 2 && (wl != 0u || stok == 0u)) { continue; }
            if (rcnt >= rcap)
            {
                rcap = rcap ? rcap * 2u : 4096u;
                raw = (WfStripRawRec*)realloc(raw, (size_t)rcap * sizeof(WfStripRawRec));
            }
            raw[rcnt++] = (WfStripRawRec){ .path = strdup(path), .s = rs, .e = re };
        }
    }
    fclose(fp);
    if (rcnt == 0u)
    {
        free(raw);
        return;
    }

    qsort(raw, rcnt, sizeof(WfStripRawRec), wf_strip_cmp_raw);

    g_wf_strip.spans = (WfStripSpan*)malloc((size_t)rcnt * sizeof(WfStripSpan));
    g_wf_strip.span_cap = rcnt;
    g_wf_strip.span_cnt = 0u;

    g_wf_strip.file_cap = 256u;
    g_wf_strip.files = (WfStripFile*)malloc((size_t)g_wf_strip.file_cap * sizeof(WfStripFile));
    g_wf_strip.file_cnt = 0u;

    uint32_t i = 0u;
    while (i < rcnt)
    {
        char* const pcopy = strdup(raw[i].path);
        const uint32_t plen = (uint32_t)strlen(pcopy);
        const uint32_t soff = g_wf_strip.span_cnt;
        uint32_t last_e = 0u;
        bool has_last = false;
        while (i < rcnt && strcmp(raw[i].path, pcopy) == 0)
        {
            // Deduplicate identical or overlapping spans (keep non-overlapping ascending)
            if (!has_last || raw[i].s > last_e)
            {
                g_wf_strip.spans[g_wf_strip.span_cnt++] = (WfStripSpan){ .s = raw[i].s, .e = raw[i].e };
                last_e = raw[i].e;
                has_last = true;
            }
            free(raw[i].path);
            i += 1u;
        }
        const uint32_t scnt = g_wf_strip.span_cnt - soff;
        if (scnt > 0u)
        {
            if (g_wf_strip.file_cnt >= g_wf_strip.file_cap)
            {
                g_wf_strip.file_cap *= 2u;
                g_wf_strip.files = (WfStripFile*)realloc(g_wf_strip.files, (size_t)g_wf_strip.file_cap * sizeof(WfStripFile));
            }
            g_wf_strip.files[g_wf_strip.file_cnt++] = (WfStripFile){
                .path = pcopy,
                .path_len = plen,
                .hash = wf_strip_hash_bytes(pcopy, plen),
                .span_off = soff,
                .span_cnt = scnt,
            };
        }
        else
        {
            free(pcopy);
        }
    }
    free(raw);

    uint32_t hcap = 256u;
    while (hcap < g_wf_strip.file_cnt * 4u) { hcap *= 2u; }
    g_wf_strip.htab = (int32_t*)malloc((size_t)hcap * sizeof(int32_t));
    memset(g_wf_strip.htab, -1, (size_t)hcap * sizeof(int32_t));
    g_wf_strip.hmask = hcap - 1u;
    for (uint32_t fi = 0u; fi < g_wf_strip.file_cnt; fi += 1u)
    {
        uint32_t slot = (uint32_t)g_wf_strip.files[fi].hash & g_wf_strip.hmask;
        while (g_wf_strip.htab[slot] >= 0) { slot = (slot + 1u) & g_wf_strip.hmask; }
        g_wf_strip.htab[slot] = (int32_t)fi;
    }
    g_wf_strip.active = (g_wf_strip.file_cnt > 0u);
}

static inline const WfStripFile* wf_strip_find_file(const char* path, uint32_t plen)
{
    if (!g_wf_strip.active || plen == 0u)
    {
        return NULL;
    }
    const uint64_t h = wf_strip_hash_bytes(path, plen);
    uint32_t slot = (uint32_t)h & g_wf_strip.hmask;
    while (g_wf_strip.htab[slot] >= 0)
    {
        const WfStripFile* const f = &g_wf_strip.files[g_wf_strip.htab[slot]];
        if (f->hash == h && f->path_len == plen && memcmp(f->path, path, plen) == 0)
        {
            return f;
        }
        slot = (slot + 1u) & g_wf_strip.hmask;
    }
    return NULL;
}

typedef struct WfStripCursor WfStripCursor;
struct WfStripCursor
{
    const WfStripSpan* spans;
    uint32_t cnt;
    uint32_t idx;
    uint64_t base;
    uint64_t next_s;
    uint64_t next_e;
};

static inline void wf_strip_cursor_bind(WfStripCursor* cur, const WfEngine* eng, uint64_t pos)
{
    cur->spans = NULL;
    cur->cnt = 0u;
    cur->idx = 0u;
    cur->base = 0u;
    cur->next_s = UINT64_MAX;
    cur->next_e = UINT64_MAX;
    if (!g_wf_strip.active)
    {
        return;
    }
    const WfIncFrame* const fr = &eng->inc_stack[eng->inc_depth];
    const char* const fp = (const char*)(eng->src + fr->file_path_off);
    const WfStripFile* const sf = wf_strip_find_file(fp, fr->file_path_len);
    if (sf == NULL)
    {
        return;
    }
    const WfStripSpan* const sp = g_wf_strip.spans + sf->span_off;
    const uint32_t cnt = sf->span_cnt;
    const uint64_t base = (uint64_t)fr->src_start;
    // Binary search first span with base + sp[m].s >= pos
    uint32_t lo = 0u, hi = cnt;
    while (lo < hi)
    {
        const uint32_t mid = lo + ((hi - lo) >> 1);
        if (base + (uint64_t)sp[mid].s < pos) { lo = mid + 1u; }
        else { hi = mid; }
    }
    cur->spans = sp;
    cur->cnt = cnt;
    cur->idx = lo;
    cur->base = base;
    if (lo < cnt)
    {
        cur->next_s = base + (uint64_t)sp[lo].s;
        cur->next_e = base + (uint64_t)sp[lo].e;
    }
}

static inline void wf_strip_cursor_advance(WfStripCursor* cur, uint64_t pos)
{
    while (cur->idx < cur->cnt && cur->base + (uint64_t)cur->spans[cur->idx].s < pos)
    {
        cur->idx += 1u;
    }
    if (cur->idx < cur->cnt)
    {
        cur->next_s = cur->base + (uint64_t)cur->spans[cur->idx].s;
        cur->next_e = cur->base + (uint64_t)cur->spans[cur->idx].e;
    }
    else
    {
        cur->next_s = UINT64_MAX;
        cur->next_e = UINT64_MAX;
    }
}

#endif
#endif
