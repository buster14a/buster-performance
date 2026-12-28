// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Capture hook for WFEJ0001 pinned per-function encoder job stream.
#pragma once

#include "wfej.h"

typedef struct WfejCapBuf WfejCapBuf;
struct WfejCapBuf
{
    WfejFunc* funcs;
    uint32_t func_count;
    uint32_t func_cap;

    WfOptPhysMop* ops;
    uint32_t op_count;
    uint32_t op_cap;

    uint32_t* labels;
    uint32_t label_count;
    uint32_t label_cap;

    WfOptEncAlign* aligns;
    uint32_t align_count;
    uint32_t align_cap;

    uint32_t* eh_ops;
    uint32_t eh_count;
    uint32_t eh_cap;

    uint8_t* text;
    uint32_t text_count;
    uint32_t text_cap;

    WfOptEncReloc* relocs;
    uint32_t reloc_count;
    uint32_t reloc_cap;

    uint32_t* label_outs;
    uint32_t label_out_count;
    uint32_t label_out_cap;

    uint32_t total_branches;
    uint32_t total_long_branches;
    uint32_t max_func_ops;
    uint32_t max_arena_off;

    uint32_t* tmp_labels;
    uint32_t tmp_label_cap;
};

static WfejCapBuf wfej_cap;

static void* wfej_cap_grow(void* old, uint32_t* cap, uint32_t need, size_t elem)
{
    void* p = old;
    if (need > *cap)
    {
        uint32_t c = *cap == 0u ? 1024u : *cap;
        while (c < need)
        {
            c *= 2u;
        }
        p = realloc(old, (size_t)c * elem);
        if (p == NULL)
        {
            fprintf(stderr, "wfej_capture: OOM\n");
            _exit(2);
        }
        *cap = c;
    }
    return p;
}

static void wfej_cap_before(const WfOptEncJob* job)
{
    if (job->label_count > 0u)
    {
        wfej_cap.tmp_labels = (uint32_t*)wfej_cap_grow(wfej_cap.tmp_labels, &wfej_cap.tmp_label_cap, job->label_count, sizeof(uint32_t));
        memcpy(wfej_cap.tmp_labels, job->label_op, (size_t)job->label_count * sizeof(uint32_t));
    }
}

static void wfej_cap_after(const WfOptEncJob* job, const WfOptEncResult* res, const WfOptEmitOut* emit, uint32_t arena_used_before)
{
    if (res->status != WF_ENC_OK)
    {
        return;
    }
    wfej_cap.funcs = (WfejFunc*)wfej_cap_grow(wfej_cap.funcs, &wfej_cap.func_cap, wfej_cap.func_count + 1u, sizeof(WfejFunc));
    WfejFunc* fn = &wfej_cap.funcs[wfej_cap.func_count];
    memset(fn, 0, sizeof(*fn));

    fn->op_off = wfej_cap.op_count;
    fn->op_count = job->op_count;
    if (job->op_count > 0u)
    {
        wfej_cap.ops = (WfOptPhysMop*)wfej_cap_grow(wfej_cap.ops, &wfej_cap.op_cap, wfej_cap.op_count + job->op_count, sizeof(WfOptPhysMop));
        memcpy(wfej_cap.ops + wfej_cap.op_count, job->ops, (size_t)job->op_count * sizeof(WfOptPhysMop));
        wfej_cap.op_count += job->op_count;
    }

    fn->label_off = wfej_cap.label_count;
    fn->label_count = job->label_count;
    if (job->label_count > 0u)
    {
        wfej_cap.labels = (uint32_t*)wfej_cap_grow(wfej_cap.labels, &wfej_cap.label_cap, wfej_cap.label_count + job->label_count, sizeof(uint32_t));
        memcpy(wfej_cap.labels + wfej_cap.label_count, wfej_cap.tmp_labels, (size_t)job->label_count * sizeof(uint32_t));
        wfej_cap.label_count += job->label_count;
    }

    fn->align_off = wfej_cap.align_count;
    fn->align_count = job->align_count;
    if (job->align_count > 0u)
    {
        wfej_cap.aligns = (WfOptEncAlign*)wfej_cap_grow(wfej_cap.aligns, &wfej_cap.align_cap, wfej_cap.align_count + job->align_count, sizeof(WfOptEncAlign));
        memcpy(wfej_cap.aligns + wfej_cap.align_count, job->aligns, (size_t)job->align_count * sizeof(WfOptEncAlign));
        wfej_cap.align_count += job->align_count;
    }

    fn->eh_off = wfej_cap.eh_count;
    fn->eh_count = emit->eh_event_count;
    if (emit->eh_event_count > 0u)
    {
        wfej_cap.eh_ops = (uint32_t*)wfej_cap_grow(wfej_cap.eh_ops, &wfej_cap.eh_cap, wfej_cap.eh_count + emit->eh_event_count, sizeof(uint32_t));
        for (uint32_t i = 0u; i < emit->eh_event_count; i += 1u)
        {
            wfej_cap.eh_ops[wfej_cap.eh_count + i] = emit->eh_events[i].op_idx;
        }
        wfej_cap.eh_count += emit->eh_event_count;
    }

    fn->text_off = wfej_cap.text_count;
    fn->expected_bytes = res->bytes;
    if (res->bytes > 0u)
    {
        wfej_cap.text = (uint8_t*)wfej_cap_grow(wfej_cap.text, &wfej_cap.text_cap, wfej_cap.text_count + res->bytes, 1u);
        memcpy(wfej_cap.text + wfej_cap.text_count, job->out, res->bytes);
        wfej_cap.text_count += res->bytes;
    }

    fn->reloc_off = wfej_cap.reloc_count;
    fn->expected_reloc_count = res->reloc_count;
    if (res->reloc_count > 0u)
    {
        wfej_cap.relocs = (WfOptEncReloc*)wfej_cap_grow(wfej_cap.relocs, &wfej_cap.reloc_cap, wfej_cap.reloc_count + res->reloc_count, sizeof(WfOptEncReloc));
        memcpy(wfej_cap.relocs + wfej_cap.reloc_count, job->relocs, (size_t)res->reloc_count * sizeof(WfOptEncReloc));
        wfej_cap.reloc_count += res->reloc_count;
    }

    fn->label_out_off = wfej_cap.label_out_count;
    if (job->label_off != NULL && job->label_count > 0u)
    {
        fn->flags |= 1u;
        wfej_cap.label_outs = (uint32_t*)wfej_cap_grow(wfej_cap.label_outs, &wfej_cap.label_out_cap, wfej_cap.label_out_count + job->label_count, sizeof(uint32_t));
        memcpy(wfej_cap.label_outs + wfej_cap.label_out_count, job->label_off, (size_t)job->label_count * sizeof(uint32_t));
        wfej_cap.label_out_count += job->label_count;
    }

    bool has_vec = false;
    for (uint32_t i = 0u; i < job->op_count; i += 1u)
    {
        if (job->ops[i].op >= BUSTER_WF_VI_OP)
        {
            has_vec = true;
            break;
        }
    }
    if (has_vec)
    {
        fn->flags |= 2u;
    }

    fn->text_base = job->text_base;
    fn->arena_used_before_enc = arena_used_before;
    fn->expected_branch_count = res->branch_count;
    fn->expected_long_branches = res->long_branches;
    fn->expected_relax_rounds = res->relax_rounds;
    fn->expected_align_pad_bytes = res->align_pad_bytes;
    fn->isa = job->isa;

    wfej_cap.total_branches += res->branch_count;
    wfej_cap.total_long_branches += res->long_branches;
    if (job->op_count > wfej_cap.max_func_ops)
    {
        wfej_cap.max_func_ops = job->op_count;
    }
    if (arena_used_before > wfej_cap.max_arena_off)
    {
        wfej_cap.max_arena_off = arena_used_before;
    }
    wfej_cap.func_count += 1u;
}

static void wfej_write_pad(FILE* f, size_t bytes)
{
    static const uint8_t z[64] = { 0 };
    const size_t pad = ((bytes + 63u) & ~(size_t)63u) - bytes;
    if (pad > 0u)
    {
        (void)fwrite(z, 1u, pad, f);
    }
}

static void wfej_cap_flush(void)
{
    const char* path = getenv("WF_ENC_CAPTURE");
    if (path == NULL || path[0] == '\0' || wfej_cap.func_count == 0u)
    {
        return;
    }
    WfejHeader hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.magic = BUSTER_WFEJ_MAGIC;
    hdr.version = BUSTER_WFEJ_VERSION;
    hdr.func_count = wfej_cap.func_count;
    hdr.total_ops = wfej_cap.op_count;
    hdr.total_labels = wfej_cap.label_count;
    hdr.total_aligns = wfej_cap.align_count;
    hdr.total_eh_queries = wfej_cap.eh_count;
    hdr.total_bytes = wfej_cap.text_count;
    hdr.total_relocs = wfej_cap.reloc_count;
    hdr.total_label_outs = wfej_cap.label_out_count;
    hdr.total_branches = wfej_cap.total_branches;
    hdr.total_long_branches = wfej_cap.total_long_branches;
    hdr.max_func_ops = wfej_cap.max_func_ops;
    hdr.max_arena_off = wfej_cap.max_arena_off;
    hdr.text_crc32c = wfej_crc32c(0u, wfej_cap.text, wfej_cap.text_count);
    hdr.relocs_crc32c = wfej_crc32c(0u, wfej_cap.relocs, (size_t)wfej_cap.reloc_count * sizeof(WfOptEncReloc));
    hdr.labels_crc32c = wfej_crc32c(0u, wfej_cap.label_outs, (size_t)wfej_cap.label_out_count * sizeof(uint32_t));

    FILE* f = fopen(path, "wb");
    if (f == NULL)
    {
        fprintf(stderr, "wfej_capture: cannot open %s\n", path);
        return;
    }
    (void)fwrite(&hdr, 1u, sizeof(hdr), f);
    wfej_write_pad(f, sizeof(hdr));
    (void)fwrite(wfej_cap.funcs, sizeof(WfejFunc), wfej_cap.func_count, f);
    wfej_write_pad(f, (size_t)wfej_cap.func_count * sizeof(WfejFunc));
    (void)fwrite(wfej_cap.ops, sizeof(WfOptPhysMop), wfej_cap.op_count, f);
    wfej_write_pad(f, (size_t)wfej_cap.op_count * sizeof(WfOptPhysMop));
    (void)fwrite(wfej_cap.labels, sizeof(uint32_t), wfej_cap.label_count, f);
    wfej_write_pad(f, (size_t)wfej_cap.label_count * sizeof(uint32_t));
    (void)fwrite(wfej_cap.aligns, sizeof(WfOptEncAlign), wfej_cap.align_count, f);
    wfej_write_pad(f, (size_t)wfej_cap.align_count * sizeof(WfOptEncAlign));
    (void)fwrite(wfej_cap.eh_ops, sizeof(uint32_t), wfej_cap.eh_count, f);
    wfej_write_pad(f, (size_t)wfej_cap.eh_count * sizeof(uint32_t));
    (void)fwrite(wfej_cap.text, 1u, wfej_cap.text_count, f);
    wfej_write_pad(f, wfej_cap.text_count);
    (void)fwrite(wfej_cap.relocs, sizeof(WfOptEncReloc), wfej_cap.reloc_count, f);
    wfej_write_pad(f, (size_t)wfej_cap.reloc_count * sizeof(WfOptEncReloc));
    (void)fwrite(wfej_cap.label_outs, sizeof(uint32_t), wfej_cap.label_out_count, f);
    wfej_write_pad(f, (size_t)wfej_cap.label_out_count * sizeof(uint32_t));
    fclose(f);
    fprintf(stderr, "[wfej_capture] wrote %s: %u funcs, %u ops, %u bytes, %u relocs, %u branches (%u long), text_crc=0x%08x\n",
            path, hdr.func_count, hdr.total_ops, hdr.total_bytes, hdr.total_relocs,
            hdr.total_branches, hdr.total_long_branches, hdr.text_crc32c);
}
