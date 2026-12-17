// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Disposable read-only measurement probe for buster#5321 and buster#5287 (zero codegen changes).
// Uses only raw syscall wrappers from c_wavefront_sys.h so it runs identically under wf_cc_start.
#ifndef BUSTER_C_WAVEFRONT_CENSUS_5321_5287_H
#define BUSTER_C_WAVEFRONT_CENSUS_5321_5287_H

#include "buster/compiler/wf_census_schema.h"

typedef struct WfcState
{
    int fd;
    bool enabled;
    bool io_err;
    uint32_t suppress;
    uint32_t buf_used;
    uint32_t next_fn_uid;
    uint32_t cur_fn_uid;
    uint32_t flush_seq;
    uint8_t cur_zero_kind;
    uint8_t cur_subsite;
    uint8_t pad[2];
    uint8_t buf[65536];
} WfcState;

static WfcState wfc_state = { .fd = -1 };

static void wfc_flush_buf(void)
{
    if (wfc_state.fd >= 0 && wfc_state.buf_used != 0u && !wfc_state.io_err)
    {
        uint32_t off = 0u;
        while (off < wfc_state.buf_used)
        {
            const ssize_t wr = write(wfc_state.fd, wfc_state.buf + off, (size_t)(wfc_state.buf_used - off));
            if (wr <= 0)
            {
                wfc_state.io_err = true;
                break;
            }
            off += (uint32_t)wr;
        }
    }
    wfc_state.buf_used = 0u;
}

static void wfc_write_bytes(const void* data, uint32_t n)
{
    if (wfc_state.enabled && !wfc_state.io_err && n != 0u)
    {
        const uint8_t* p = (const uint8_t*)data;
        uint32_t rem = n;
        while (rem != 0u)
        {
            const uint32_t space = (uint32_t)sizeof(wfc_state.buf) - wfc_state.buf_used;
            if (space == 0u)
            {
                wfc_flush_buf();
                if (wfc_state.io_err)
                {
                    break;
                }
            }
            const uint32_t take = rem < ((uint32_t)sizeof(wfc_state.buf) - wfc_state.buf_used)
                                      ? rem
                                      : ((uint32_t)sizeof(wfc_state.buf) - wfc_state.buf_used);
            memcpy(wfc_state.buf + wfc_state.buf_used, p, take);
            wfc_state.buf_used += take;
            p += take;
            rem -= take;
        }
    }
}

static void wfc_write_rec(uint32_t type, const void* body, uint32_t body_bytes, const void* extra, uint32_t extra_bytes)
{
    if (wfc_state.enabled && wfc_state.suppress == 0u && !wfc_state.io_err)
    {
        const WfcRecHdr hdr = {
            .type = type,
            .payload_bytes = body_bytes + extra_bytes,
        };
        wfc_write_bytes(&hdr, (uint32_t)sizeof(hdr));
        if (body_bytes != 0u)
        {
            wfc_write_bytes(body, body_bytes);
        }
        if (extra_bytes != 0u)
        {
            wfc_write_bytes(extra, extra_bytes);
        }
    }
}

static bool wfc_open(const char* path)
{
    bool ok = false;
    if (path != NULL && path[0] != '\0')
    {
        const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0)
        {
            wfc_state.fd = fd;
            wfc_state.enabled = true;
            wfc_state.io_err = false;
            wfc_state.suppress = 0u;
            wfc_state.buf_used = 0u;
            wfc_state.next_fn_uid = 1u;
            wfc_state.cur_fn_uid = 0u;
            wfc_state.flush_seq = 0u;
            wfc_state.cur_zero_kind = WFC_CZ_ZERO_DECL;
            wfc_state.cur_subsite = WFC_SUB_NONE;
            const WfcFileHdr fh = { .magic = WFC_MAGIC, .version = WFC_VERSION };
            wfc_write_bytes(&fh, (uint32_t)sizeof(fh));
            ok = !wfc_state.io_err;
        }
    }
    return ok;
}

static void wfc_close(void)
{
    if (wfc_state.fd >= 0)
    {
        wfc_flush_buf();
        (void)close(wfc_state.fd);
        wfc_state.fd = -1;
        wfc_state.enabled = false;
    }
}

static void wfc_on_unit_begin(uint32_t unit_id, const char* path)
{
    const uint32_t plen = path != NULL ? (uint32_t)strlen(path) : 0u;
    const WfcUnitBegin rec = { .unit_id = unit_id, .path_len = plen };
    wfc_state.cur_fn_uid = 0u;
    wfc_write_rec(WFC_REC_UNIT_BEGIN, &rec, (uint32_t)sizeof(rec), path, plen);
}

static void wfc_on_unit_end(const WfEngine* eng, uint32_t unit_id)
{
    const WfcUnitEnd rec = {
        .unit_id = unit_id,
        .failed = eng->failed ? 1u : 0u,
        .text_used = eng->text_used,
        .reserved = 0u,
        .total_mops = eng->stats.total_mops,
    };
    wfc_write_rec(WFC_REC_UNIT_END, &rec, (uint32_t)sizeof(rec), NULL, 0u);
}

static uint32_t wfc_on_func_begin(
    const WfEngine* eng, uint32_t fn_id, uint32_t fn_start_lbl, uint32_t epilogue_label,
    uint32_t used_callee, uint32_t param_next_callee, uint32_t fn_gen, uint32_t prolog_mc,
    uint64_t mop_start_global)
{
    uint32_t uid = 0u;
    if (wfc_state.enabled && wfc_state.suppress == 0u)
    {
        uid = wfc_state.next_fn_uid++;
        wfc_state.cur_fn_uid = uid;
        const char* name = "";
        uint32_t nlen = 0u;
        if (fn_id != 0u)
        {
            name = (const char*)wf_ident_ptr(eng, fn_id);
            nlen = eng->ident_str_len[fn_id];
        }
        const WfcFuncBegin rec = {
            .fn_uid = uid,
            .fn_start_lbl = fn_start_lbl,
            .epilogue_label = epilogue_label,
            .used_callee = used_callee,
            .param_next_callee = param_next_callee,
            .fn_gen = fn_gen,
            .prolog_mc = prolog_mc,
            .name_len = nlen,
            .mop_start_global = mop_start_global,
        };
        wfc_write_rec(WFC_REC_FUNC_BEGIN, &rec, (uint32_t)sizeof(rec), name, nlen);
    }
    return uid;
}

static void wfc_on_func_end(
    uint32_t fn_uid, uint32_t fn_end_lbl, uint32_t ep_used_callee, uint32_t fn_next_callee,
    uint32_t prolog_buffered, uint32_t total_below_rbp, uint64_t epilog_mop_global, uint64_t mop_end_global)
{
    if (wfc_state.enabled && wfc_state.suppress == 0u)
    {
        const WfcFuncEnd rec = {
            .fn_uid = fn_uid,
            .fn_end_lbl = fn_end_lbl,
            .ep_used_callee = ep_used_callee,
            .fn_next_callee = fn_next_callee,
            .prolog_buffered = prolog_buffered,
            .total_below_rbp = total_below_rbp,
            .epilog_mop_global = epilog_mop_global,
            .mop_end_global = mop_end_global,
        };
        wfc_write_rec(WFC_REC_FUNC_END, &rec, (uint32_t)sizeof(rec), NULL, 0u);
        wfc_state.cur_fn_uid = 0u;
    }
}

static void wfc_on_local_slot(int32_t slot_off, uint32_t byte_size, uint32_t flags)
{
    if (wfc_state.enabled && wfc_state.suppress == 0u)
    {
        const WfcLocalSlot rec = {
            .fn_uid = wfc_state.cur_fn_uid,
            .slot_off = slot_off,
            .byte_size = byte_size,
            .flags = flags,
        };
        wfc_write_rec(WFC_REC_LOCAL_SLOT, &rec, (uint32_t)sizeof(rec), NULL, 0u);
    }
}

static void wfc_on_flush(const WfEngine* eng, uint32_t total)
{
    if (wfc_state.enabled && wfc_state.suppress == 0u && total != 0u)
    {
        const WfcFlush rec = {
            .flush_id = wfc_state.flush_seq++,
            .mop_count = total,
            .text_start = eng->text_used,
            .reserved = 0u,
            .global_mop_base = eng->stats.total_mops,
        };
        wfc_write_rec(WFC_REC_FLUSH, &rec, (uint32_t)sizeof(rec), eng->mops, total * (uint32_t)sizeof(uint64_t));
    }
}

static void wfc_on_copy_zero(
    uint8_t kind, uint8_t subsite, uint8_t dst_base, uint8_t src_base,
    int32_t dst_disp, int32_t src_disp, uint32_t raw_nbytes, uint32_t eff_nbytes,
    uint64_t mop_start_global, uint64_t mop_end_global, uint32_t path_taken)
{
    if (wfc_state.enabled && wfc_state.suppress == 0u)
    {
        const WfcCopyZero rec = {
            .fn_uid = wfc_state.cur_fn_uid,
            .kind = kind,
            .subsite = subsite,
            .dst_base = dst_base,
            .src_base = src_base,
            .dst_disp = dst_disp,
            .src_disp = src_disp,
            .raw_nbytes = raw_nbytes,
            .eff_nbytes = eff_nbytes,
            .mop_start_global = mop_start_global,
            .mop_end_global = mop_end_global,
            .path_taken = path_taken,
            .reserved = 0u,
        };
        wfc_write_rec(WFC_REC_COPY_ZERO, &rec, (uint32_t)sizeof(rec), NULL, 0u);
    }
}

static void wfc_on_init_mem_span(int32_t base_slot, uint32_t total_bytes, uint64_t mop_start_global, uint64_t mop_end_global)
{
    if (wfc_state.enabled && wfc_state.suppress == 0u)
    {
        const WfcInitMemSpan rec = {
            .fn_uid = wfc_state.cur_fn_uid,
            .base_slot = base_slot,
            .total_bytes = total_bytes,
            .reserved = 0u,
            .mop_start_global = mop_start_global,
            .mop_end_global = mop_end_global,
        };
        wfc_write_rec(WFC_REC_INIT_MEM_SPAN, &rec, (uint32_t)sizeof(rec), NULL, 0u);
    }
}

static void wfc_on_raw_reloc(uint32_t text_off, uint32_t nbytes)
{
    if (wfc_state.enabled && wfc_state.suppress == 0u)
    {
        const WfcRawReloc rec = {
            .fn_uid = wfc_state.cur_fn_uid,
            .nbytes = nbytes,
            .text_off = text_off,
            .reserved = 0u,
        };
        wfc_write_rec(WFC_REC_RAW_RELOC, &rec, (uint32_t)sizeof(rec), NULL, 0u);
    }
}

static void wfc_on_tile_patch(const WfEngine* eng)
{
    if (wfc_state.enabled && wfc_state.suppress == 0u)
    {
        const WfcTilePatch rec = {
            .label_count = eng->label_count,
            .patch_count = eng->patch_count,
            .text_used = eng->text_used,
            .reserved = 0u,
        };
        wfc_write_rec(WFC_REC_TILE_PATCH, &rec, (uint32_t)sizeof(rec), NULL, 0u);
    }
}

#endif
