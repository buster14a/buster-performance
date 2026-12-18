#!/usr/bin/env python3
"""Generate disposable #5304 hardware-validation variants:
1) c_5304_packed: independent 16-dword-aligned + 4-slot zero-guard inl_data cursor (with THP)
2) c_inl_4k: stock layout with MADV_NOHUGEPAGE on inl_data
3) c_5304_4k: #5304 packed inl_data + MADV_NOHUGEPAGE
"""
import os, shutil, sys

src_root = sys.argv[1]
dst_packed = sys.argv[2]
dst_4k = sys.argv[3]
dst_packed_4k = sys.argv[4]

def make_packed(dst, no_thp):
    if os.path.exists(dst):
        shutil.rmtree(dst)
    shutil.copytree(src_root, dst)

    # 1. c_wavefront_base.h: add inl_data_used to WfEngine and data_off to WfDeferredInline
    bh = os.path.join(dst, "src/buster/compiler/c_wavefront_base.h")
    s = open(bh).read()
    old1 = "    uint32_t inl_tok_used;\n    uint32_t inl_tok_cap;"
    new1 = "    uint32_t inl_tok_used;\n    uint32_t inl_data_used;\n    uint32_t inl_tok_cap;"
    assert old1 in s, "bh old1"
    s = s.replace(old1, new1, 1)
    old2 = "    uint32_t param_off;\n    uint32_t tok_off;\n    uint32_t tok_count;"
    new2 = "    uint32_t param_off;\n    uint32_t tok_off;\n    uint32_t data_off;\n    uint32_t tok_count;"
    assert old2 in s, "bh old2"
    s = s.replace(old2, new2, 1)
    open(bh, "w").write(s)

    # 2. c_wavefront_lower.c
    lp = os.path.join(dst, "src/buster/compiler/c_wavefront_lower.c")
    s = open(lp).read()

    old_sb = """static inline uint32_t wf_inl_store_body(WfEngine* eng, const WfTile* tile, uint32_t body_start, uint32_t tok_count)
{
    uint32_t toff = eng->inl_tok_used;
    if (__builtin_expect(eng->lazy_static_fns, 0))
    {
        toff = (toff + 63u) & ~63u;
        memset(eng->inl_kind + toff + tok_count, 0, BUSTER_WF_TILE_PAD);
        eng->inl_tok_used = toff + tok_count + BUSTER_WF_TILE_PAD;
    }
    else
    {
        eng->inl_tok_used = toff + tok_count;
    }
    memcpy(eng->inl_kind + toff, tile->kind + body_start, tok_count);
    memcpy(eng->inl_data + toff, tile->data + body_start, (size_t)tok_count * sizeof(uint32_t));
    return toff;
}"""

    new_sb = """static inline uint32_t wf_inl_store_body(WfEngine* eng, const WfTile* tile, uint32_t body_start, uint32_t tok_count, uint32_t* out_doff)
{
    uint32_t toff = eng->inl_tok_used;
    uint32_t doff = eng->inl_data_used;
    if (__builtin_expect(eng->lazy_static_fns, 0))
    {
        toff = (toff + 63u) & ~63u;
        memset(eng->inl_kind + toff + tok_count, 0, BUSTER_WF_TILE_PAD);
        eng->inl_tok_used = toff + tok_count + BUSTER_WF_TILE_PAD;
        doff = (doff + 15u) & ~15u;
        memset(eng->inl_data + doff + tok_count, 0, 16u);
        eng->inl_data_used = doff + tok_count + 4u;
    }
    else
    {
        eng->inl_tok_used = toff + tok_count;
        eng->inl_data_used = doff + tok_count;
    }
    memcpy(eng->inl_kind + toff, tile->kind + body_start, tok_count);
    memcpy(eng->inl_data + doff, tile->data + body_start, (size_t)tok_count * sizeof(uint32_t));
    *out_doff = doff;
    return toff;
}"""
    assert old_sb in s, "lp old_sb"
    s = s.replace(old_sb, new_sb, 1)

    # prefetch
    old_pf = "    const uint8_t* const dd = (const uint8_t*)(eng->inl_data + d->tok_off);"
    new_pf = "    const uint8_t* const dd = (const uint8_t*)(eng->inl_data + d->data_off);"
    assert old_pf in s, "lp old_pf"
    s = s.replace(old_pf, new_pf, 1)

    # Callsite 1: wf_defer_static_inline_cold
    old_c1 = """                const uint32_t toff = wf_inl_store_body(eng, eng->tile, body_start, tok_count);
                WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;
                defs[eng->inl_def_count++] = (WfDeferredInline){
                    .name_id = name_id,
                    .ret_ty = ret_ty,
                    .fn_flags = fn_flags,
                    .nparams = nparams,
                    .param_off = poff,
                    .tok_off = toff,
                    .tok_count = tok_count,"""
    new_c1 = """                uint32_t doff = 0u;
                const uint32_t toff = wf_inl_store_body(eng, eng->tile, body_start, tok_count, &doff);
                WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;
                defs[eng->inl_def_count++] = (WfDeferredInline){
                    .name_id = name_id,
                    .ret_ty = ret_ty,
                    .fn_flags = fn_flags,
                    .nparams = nparams,
                    .param_off = poff,
                    .tok_off = toff,
                    .data_off = doff,
                    .tok_count = tok_count,"""
    assert old_c1 in s, "lp old_c1"
    s = s.replace(old_c1, new_c1, 1)

    # Callsite 2: wf_try_defer_inline_lazy_cold
    old_c2 = """                    const uint32_t toff = wf_inl_store_body(eng, tile, body_start, tok_count);
                    WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;
                    defs[eng->inl_def_count++] = (WfDeferredInline){
                        .name_id = name_id,
                        .ret_ty = base_ty,
                        .fn_flags = 1u,
                        .nparams = plen,
                        .param_off = off,
                        .tok_off = toff,
                        .tok_count = tok_count,"""
    new_c2 = """                    uint32_t doff = 0u;
                    const uint32_t toff = wf_inl_store_body(eng, tile, body_start, tok_count, &doff);
                    WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;
                    defs[eng->inl_def_count++] = (WfDeferredInline){
                        .name_id = name_id,
                        .ret_ty = base_ty,
                        .fn_flags = 1u,
                        .nparams = plen,
                        .param_off = off,
                        .tok_off = toff,
                        .data_off = doff,
                        .tok_count = tok_count,"""
    assert old_c2 in s, "lp old_c2"
    s = s.replace(old_c2, new_c2, 1)

    # wf_unit_resolve_unity_cold
    old_ur = """            if (!eng->inl_store_huge)
            {
                (void)madvise((void*)lo, (size_t)(hi - lo), MADV_HUGEPAGE);
                eng->inl_store_huge = true;
            }
            const uint32_t first_tok = (uint32_t)((lo - (uintptr_t)eng->inl_data + 3u) >> 2);
            if (eng->inl_tok_used < first_tok)
            {
                eng->inl_tok_used = first_tok;
            }"""
    madv_arg = "MADV_NOHUGEPAGE" if no_thp else "MADV_HUGEPAGE"
    new_ur = f"""            if (!eng->inl_store_huge)
            {{
                (void)madvise((void*)lo, (size_t)(hi - lo), {madv_arg});
                eng->inl_store_huge = true;
            }}
            const uint32_t first_tok = (uint32_t)((lo - (uintptr_t)eng->inl_data + 3u) >> 2);
            if (eng->inl_tok_used < first_tok)
            {{
                eng->inl_tok_used = first_tok;
            }}
            if (eng->inl_data_used < first_tok)
            {{
                eng->inl_data_used = first_tok;
            }}"""
    assert old_ur in s, "lp old_ur"
    s = s.replace(old_ur, new_ur, 1)

    # wf_emit_referenced_inlines_cold: copyback & far_store
    old_cb = "                    memcpy(own_data + bpos, eng->inl_data + d->tok_off, (size_t)d->tok_count * sizeof(uint32_t));"
    new_cb = "                    memcpy(own_data + bpos, eng->inl_data + d->data_off, (size_t)d->tok_count * sizeof(uint32_t));"
    assert old_cb in s, "lp old_cb"
    s = s.replace(old_cb, new_cb, 1)

    old_fs = "                    tile->data = eng->inl_data + d->tok_off;"
    new_fs = "                    tile->data = eng->inl_data + d->data_off;"
    assert old_fs in s, "lp old_fs"
    s = s.replace(old_fs, new_fs, 1)
    open(lp, "w").write(s)

    # 3. c_wavefront.c: grow, reset, preamble, and optional MADV_NOHUGEPAGE
    wp = os.path.join(dst, "src/buster/compiler/c_wavefront.c")
    sw = open(wp).read()
    old_gr = "                    memcpy(nd, eng->inl_data, (size_t)eng->inl_tok_used * sizeof(uint32_t));"
    new_gr = "                    memcpy(nd, eng->inl_data, (size_t)eng->inl_data_used * sizeof(uint32_t));"
    assert old_gr in sw, "wp old_gr"
    sw = sw.replace(old_gr, new_gr, 1)

    old_rs = "    eng->inl_tok_used = 0u;"
    new_rs = "    eng->inl_tok_used = 0u;\n    eng->inl_data_used = 0u;"
    assert old_rs in sw, "wp old_rs"
    sw = sw.replace(old_rs, new_rs, 1)

    old_pr1 = "            ok = ok && wf_pre_put(pool, WF_PRE_K_TABLE, WF_PT_INL_DATA, 0u, eng->inl_data, eng->inl_tok_used * 4u);"
    new_pr1 = "            ok = ok && wf_pre_put(pool, WF_PRE_K_TABLE, WF_PT_INL_DATA, 0u, eng->inl_data, eng->inl_data_used * 4u);"
    assert old_pr1 in sw, "wp old_pr1"
    sw = sw.replace(old_pr1, new_pr1, 1)

    old_pr2 = "        ok = ok && BUSTER_WF_PRE_FIELD(pool, eng, inl_tok_used);"
    new_pr2 = "        ok = ok && BUSTER_WF_PRE_FIELD(pool, eng, inl_tok_used);\n        ok = ok && BUSTER_WF_PRE_FIELD(pool, eng, inl_data_used);"
    assert old_pr2 in sw, "wp old_pr2"
    sw = sw.replace(old_pr2, new_pr2, 1)

    if no_thp:
        old_m = "                (void)madvise(eng->inl_data, (uint64_t)eng->inl_tok_cap * 5u, MADV_HUGEPAGE);"
        new_m = "                (void)madvise(eng->inl_data, (uint64_t)eng->inl_tok_cap * 5u, MADV_NOHUGEPAGE);"
        assert old_m in sw, "wp old_m"
        sw = sw.replace(old_m, new_m, 1)

    open(wp, "w").write(sw)

def make_stock_4k(dst):
    if os.path.exists(dst):
        shutil.rmtree(dst)
    shutil.copytree(src_root, dst)
    wp = os.path.join(dst, "src/buster/compiler/c_wavefront.c")
    sw = open(wp).read()
    old_m = "                (void)madvise(eng->inl_data, (uint64_t)eng->inl_tok_cap * 5u, MADV_HUGEPAGE);"
    new_m = "                (void)madvise(eng->inl_data, (uint64_t)eng->inl_tok_cap * 5u, MADV_NOHUGEPAGE);"
    assert old_m in sw
    sw = sw.replace(old_m, new_m, 1)
    open(wp, "w").write(sw)
    lp = os.path.join(dst, "src/buster/compiler/c_wavefront_lower.c")
    sl = open(lp).read()
    old_u = "                (void)madvise((void*)lo, (size_t)(hi - lo), MADV_HUGEPAGE);"
    new_u = "                (void)madvise((void*)lo, (size_t)(hi - lo), MADV_NOHUGEPAGE);"
    assert old_u in sl
    sl = sl.replace(old_u, new_u, 1)
    open(lp, "w").write(sl)

make_packed(dst_packed, False)
make_stock_4k(dst_4k)
make_packed(dst_packed_4k, True)
print("5304 variants generated OK")
