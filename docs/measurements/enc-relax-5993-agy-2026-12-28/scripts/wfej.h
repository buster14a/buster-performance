// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Pinned per-function machine-op stream format (WFEJ0001) for #5993 encoder analysis & replay.
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <buster/compiler/opt/x86_64/enc.h>

#define BUSTER_WFEJ_MAGIC UINT64_C(0x313030304A454657) // "WFEJ0001"
#define BUSTER_WFEJ_VERSION 1u

typedef struct WfejHeader WfejHeader;
struct WfejHeader
{
    uint64_t magic;
    uint32_t version;
    uint32_t func_count;
    uint32_t total_ops;
    uint32_t total_labels;
    uint32_t total_aligns;
    uint32_t total_eh_queries;
    uint32_t total_bytes;
    uint32_t total_relocs;
    uint32_t total_label_outs;
    uint32_t total_branches;
    uint32_t total_long_branches;
    uint32_t max_func_ops;
    uint32_t max_arena_off;
    uint32_t text_crc32c;
    uint32_t relocs_crc32c;
    uint32_t labels_crc32c;
};

typedef struct WfejFunc WfejFunc;
struct WfejFunc
{
    uint32_t op_off;
    uint32_t op_count;
    uint32_t label_off;
    uint32_t label_count;
    uint32_t align_off;
    uint32_t align_count;
    uint32_t eh_off;
    uint32_t eh_count;
    uint32_t text_off;
    uint32_t expected_bytes;
    uint32_t reloc_off;
    uint32_t expected_reloc_count;
    uint32_t label_out_off;
    uint32_t text_base;
    uint32_t arena_used_before_enc;
    uint32_t expected_branch_count;
    uint32_t expected_long_branches;
    uint32_t expected_relax_rounds;
    uint32_t expected_align_pad_bytes;
    uint32_t flags; // bit 0: need_label_off, bit 1: has_vec
    uint64_t isa;
};

typedef struct WfejStream WfejStream;
struct WfejStream
{
    WfejHeader hdr;
    WfejFunc* funcs;
    WfOptPhysMop* ops;
    uint32_t* label_op;
    WfOptEncAlign* aligns;
    uint32_t* eh_ops;
    uint8_t* expected_text;
    WfOptEncReloc* expected_relocs;
    uint32_t* expected_label_off;
    uint8_t* raw_buf;
    size_t raw_size;
};

static inline uint32_t wfej_crc32c(uint32_t crc, const void* data, size_t len)
{
    const uint8_t* p = (const uint8_t*)data;
    size_t i = 0u;
    uint64_t c = (uint64_t)~crc;
    while (i + 8u <= len)
    {
        uint64_t v = 0u;
        memcpy(&v, p + i, 8u);
        c = __builtin_ia32_crc32di(c, v);
        i += 8u;
    }
    while (i < len)
    {
        c = __builtin_ia32_crc32qi((uint32_t)c, p[i]);
        i += 1u;
    }
    return (uint32_t)~c;
}

static bool wfej_load(const char* path, WfejStream* s)
{
    memset(s, 0, sizeof(*s));
    FILE* f = fopen(path, "rb");
    bool ok = f != NULL;
    if (ok)
    {
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        rewind(f);
        ok = sz >= (long)sizeof(WfejHeader);
        if (ok)
        {
            s->raw_size = (size_t)sz;
            // Extra 64 bytes trailing padding only for safe raw buffer allocation, NOT relied on by encoder
            s->raw_buf = (uint8_t*)aligned_alloc(64u, (s->raw_size + 63u) & ~(size_t)63u);
            ok = s->raw_buf != NULL && fread(s->raw_buf, 1u, s->raw_size, f) == s->raw_size;
        }
        fclose(f);
    }
    if (ok)
    {
        memcpy(&s->hdr, s->raw_buf, sizeof(WfejHeader));
        ok = s->hdr.magic == BUSTER_WFEJ_MAGIC && s->hdr.version == BUSTER_WFEJ_VERSION;
    }
    if (ok)
    {
        size_t pos = (sizeof(WfejHeader) + 63u) & ~(size_t)63u;
        size_t sz_funcs = (size_t)s->hdr.func_count * sizeof(WfejFunc);
        size_t sz_ops = (size_t)s->hdr.total_ops * sizeof(WfOptPhysMop);
        size_t sz_labels = (size_t)s->hdr.total_labels * sizeof(uint32_t);
        size_t sz_aligns = (size_t)s->hdr.total_aligns * sizeof(WfOptEncAlign);
        size_t sz_eh = (size_t)s->hdr.total_eh_queries * sizeof(uint32_t);
        size_t sz_text = (size_t)s->hdr.total_bytes;
        size_t sz_relocs = (size_t)s->hdr.total_relocs * sizeof(WfOptEncReloc);
        size_t sz_lout = (size_t)s->hdr.total_label_outs * sizeof(uint32_t);

        s->funcs = (WfejFunc*)(void*)(s->raw_buf + pos);
        pos = (pos + sz_funcs + 63u) & ~(size_t)63u;
        s->ops = (WfOptPhysMop*)(void*)(s->raw_buf + pos);
        pos = (pos + sz_ops + 63u) & ~(size_t)63u;
        s->label_op = (uint32_t*)(void*)(s->raw_buf + pos);
        pos = (pos + sz_labels + 63u) & ~(size_t)63u;
        s->aligns = (WfOptEncAlign*)(void*)(s->raw_buf + pos);
        pos = (pos + sz_aligns + 63u) & ~(size_t)63u;
        s->eh_ops = (uint32_t*)(void*)(s->raw_buf + pos);
        pos = (pos + sz_eh + 63u) & ~(size_t)63u;
        s->expected_text = s->raw_buf + pos;
        pos = (pos + sz_text + 63u) & ~(size_t)63u;
        s->expected_relocs = (WfOptEncReloc*)(void*)(s->raw_buf + pos);
        pos = (pos + sz_relocs + 63u) & ~(size_t)63u;
        s->expected_label_off = (uint32_t*)(void*)(s->raw_buf + pos);
        pos = (pos + sz_lout + 63u) & ~(size_t)63u;
        ok = pos <= s->raw_size;
        if (ok)
        {
            const uint32_t tc = wfej_crc32c(0u, s->expected_text, sz_text);
            const uint32_t rc = wfej_crc32c(0u, s->expected_relocs, sz_relocs);
            const uint32_t lc = wfej_crc32c(0u, s->expected_label_off, sz_lout);
            ok = tc == s->hdr.text_crc32c && rc == s->hdr.relocs_crc32c && lc == s->hdr.labels_crc32c;
        }
    }
    if (!ok)
    {
        free(s->raw_buf);
        memset(s, 0, sizeof(*s));
    }
    return ok;
}

static void wfej_free(WfejStream* s)
{
    free(s->raw_buf);
    memset(s, 0, sizeof(*s));
}
