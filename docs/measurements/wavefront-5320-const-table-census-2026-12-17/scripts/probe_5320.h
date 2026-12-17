// Step 0 Census Probe for buster14a/buster#5320 (read-only instrumentation, zero semantic changes).
#ifndef BUSTER_WF_PROBE_5320_H
#define BUSTER_WF_PROBE_5320_H

#ifdef BUSTER_WF_CENSUS_5320

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct WfP5320StreamState WfP5320StreamState;
struct WfP5320StreamState
{
    bool active;
    bool is_static;
    bool is_local_static;
    uint32_t name_id;
    uint32_t gty;
    uint32_t elem_ty;
    uint32_t assign_off;
    uint32_t lbrace_off;
    uint8_t lbrace_mac;
    uint32_t exp_toks;
    uint32_t exp_toks_macro;
    uint32_t rb_toks;
    uint32_t rb_elems;
    uint32_t rb_src_bytes;
    uint32_t rb_hex_elems;
    uint32_t rb_dec_elems;
    uint32_t toks_fast_decl;
    uint32_t toks_flat_int;
    uint32_t toks_flat_struct;
    uint32_t toks_flat_2d;
    uint32_t toks_general_step;
};

typedef struct WfP5320FileEntry WfP5320FileEntry;
struct WfP5320FileEntry
{
    uint32_t src_start;
    uint32_t src_end;
    char path[384];
};

typedef struct WfP5320UnitTotals WfP5320UnitTotals;
struct WfP5320UnitTotals
{
    uint64_t total_exp_toks;
    uint64_t total_exp_toks_macro;
    uint64_t total_rb_toks;
    uint64_t total_rb_elems;
    uint64_t total_rb_src_bytes;
    uint64_t total_fast_decl_toks;
    uint64_t total_flat_int_toks;
    uint64_t total_flat_struct_toks;
    uint64_t total_flat_2d_toks;
    uint64_t total_general_step_toks;
    uint64_t total_tables_logged;
};

static FILE* g_p5320_fp = NULL;
static bool g_p5320_inited = false;
static uint32_t g_p5320_init_depth = 0u;
static WfP5320StreamState g_p5320_cur_mem;
static WfP5320StreamState g_p5320_stream;
static WfP5320StreamState* g_p5320_active_step = NULL;
static WfP5320UnitTotals g_p5320_tot;
static char g_p5320_unit_path[512];
static uint32_t g_p5320_cur_decl_name = 0u;
static bool g_p5320_cur_decl_static = false;
static bool g_p5320_cur_decl_local = false;
static uint32_t g_p5320_cur_assign_off = 0u;
static uint8_t g_p5320_defer_mac[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD];

#define P5320_MAX_FILES 8192u
static WfP5320FileEntry g_p5320_files[P5320_MAX_FILES];
static uint32_t g_p5320_file_count = 0u;

// Read-only probe-private identifier hash table built from eng->ident_str_off[1..ident_count]
#define P5320_HT_SIZE 131072u
#define P5320_HT_MASK (P5320_HT_SIZE - 1u)
static uint32_t g_p5320_ht_id[P5320_HT_SIZE];
static uint32_t g_p5320_ht_built_count = 0u;
static uint32_t g_p5320_ht_unit_gen = 0u;
static uint32_t g_p5320_unit_gen = 1u;

static inline uint32_t p5320_fnv1a(const uint8_t* s, uint32_t len)
{
    uint32_t h = 2166136261u;
    for (uint32_t i = 0u; i < len; i += 1u)
    {
        h ^= (uint32_t)s[i];
        h *= 16777619u;
    }
    return h;
}

static void p5320_ensure_open(void)
{
    if (!g_p5320_inited)
    {
        g_p5320_inited = true;
        const char* out = getenv("BUSTER_WF_CENSUS_5320_OUT");
        if (out != NULL && out[0] != '\0')
        {
            g_p5320_fp = fopen(out, "a");
            if (g_p5320_fp != NULL)
            {
                if (ftell(g_p5320_fp) == 0)
                {
                    fprintf(g_p5320_fp,
                        "rec_type\tunit\tfile\tline\tname\tstorage\telem_class\tflat_reject\t"
                        "elem_size\tn_elems\tdata_bytes\traw_src_bytes\traw_toks\texp_toks\t"
                        "exp_toks_macro\trb_toks\trb_elems\trb_src_bytes\trb_hex_elems\trb_dec_elems\t"
                        "toks_fast_decl\ttoks_flat_int\ttoks_flat_struct\ttoks_flat_2d\ttoks_general_step\t"
                        "lbrace_mac\trbrace_mac\tsame_file\traw_brace_ok\tlines\thas_crlf\t"
                        "has_hash\thas_splice\thas_comment\traw_idents\traw_macro_idents\traw_fn_macros\t"
                        "raw_obj_macros\traw_simple_int_macros\traw_enum_idents\traw_other_idents\t"
                        "raw_nums\traw_hex2\traw_dec_u8\traw_neg\traw_unary_plus\traw_wide\traw_float\t"
                        "raw_octal\traw_num_suffix\traw_str_char\traw_expr_ops\traw_designators\traw_nested_lbrace\t"
                        "tier_a_all\ttier_a_resid_toks\ttier_b_macrofree\ttier_b_simple_objmac\n");
                }
            }
        }
    }
}

static void p5320_record_file(uint32_t s, uint32_t e, const char* path, uint32_t path_len)
{
    if (s >= e) return;
    for (uint32_t i = 0u; i < g_p5320_file_count; i += 1u)
    {
        if (g_p5320_files[i].src_start == s && g_p5320_files[i].src_end == e) return;
    }
    if (g_p5320_file_count < P5320_MAX_FILES)
    {
        WfP5320FileEntry* fe = &g_p5320_files[g_p5320_file_count++];
        fe->src_start = s;
        fe->src_end = e;
        const uint32_t cl = path_len < sizeof(fe->path) - 1u ? path_len : (uint32_t)(sizeof(fe->path) - 1u);
        memcpy(fe->path, path, cl);
        fe->path[cl] = '\0';
    }
}

static void p5320_begin_unit(const WfEngine* eng)
{
    p5320_ensure_open();
    g_p5320_unit_gen += 1u;
    g_p5320_ht_built_count = 0u;
    g_p5320_file_count = 0u;
    g_p5320_init_depth = 0u;
    memset(&g_p5320_cur_mem, 0, sizeof(g_p5320_cur_mem));
    memset(&g_p5320_stream, 0, sizeof(g_p5320_stream));
    g_p5320_active_step = NULL;
    memset(&g_p5320_tot, 0, sizeof(g_p5320_tot));
    const uint32_t pl = eng->inc_stack[0].file_path_len;
    const uint32_t cl = pl < sizeof(g_p5320_unit_path) - 1u ? pl : (uint32_t)(sizeof(g_p5320_unit_path) - 1u);
    if (cl > 0u && eng->inc_stack[0].file_path_off + cl <= eng->src_arena_used)
    {
        memcpy(g_p5320_unit_path, eng->src + eng->inc_stack[0].file_path_off, cl);
        g_p5320_unit_path[cl] = '\0';
    }
    else
    {
        snprintf(g_p5320_unit_path, sizeof(g_p5320_unit_path), "<unknown>");
    }
    p5320_record_file(0u, (uint32_t)eng->src_len, g_p5320_unit_path, (uint32_t)strlen(g_p5320_unit_path));
}

static void p5320_end_unit(const WfEngine* eng)
{
    if (g_p5320_fp == NULL) return;
    fprintf(g_p5320_fp,
        "UNIT_SUMMARY\t%s\t-\t0\t-\t-\t-\t-\t0\t0\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t0\t0\t"
        "%llu\t%llu\t%llu\t%llu\t%llu\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\n",
        g_p5320_unit_path,
        eng->data_used,
        (unsigned long long)eng->src_len,
        (unsigned long long)eng->stats.total_tokens,
        (unsigned long long)g_p5320_tot.total_exp_toks,
        (unsigned long long)g_p5320_tot.total_exp_toks_macro,
        (unsigned long long)g_p5320_tot.total_rb_toks,
        (unsigned long long)g_p5320_tot.total_rb_elems,
        (unsigned long long)g_p5320_tot.total_rb_src_bytes,
        (unsigned long long)g_p5320_tot.total_fast_decl_toks,
        (unsigned long long)g_p5320_tot.total_flat_int_toks,
        (unsigned long long)g_p5320_tot.total_flat_struct_toks,
        (unsigned long long)g_p5320_tot.total_flat_2d_toks,
        (unsigned long long)g_p5320_tot.total_general_step_toks);
    fflush(g_p5320_fp);
}

static void p5320_sync_ident_ht(const WfEngine* eng)
{
    if (g_p5320_ht_unit_gen != g_p5320_unit_gen)
    {
        memset(g_p5320_ht_id, 0, sizeof(g_p5320_ht_id));
        g_p5320_ht_built_count = 0u;
        g_p5320_ht_unit_gen = g_p5320_unit_gen;
    }
    const uint32_t cur = eng->ident_count;
    for (uint32_t id = g_p5320_ht_built_count + 1u; id <= cur; id += 1u)
    {
        const uint32_t len = eng->ident_str_len[id];
        if (len == 0u) continue;
        const uint8_t* const sptr = wf_ident_ptr(eng, id);
        uint32_t slot = p5320_fnv1a(sptr, len) & P5320_HT_MASK;
        for (uint32_t p = 0u; p < P5320_HT_SIZE; p += 1u)
        {
            if (g_p5320_ht_id[slot] == 0u)
            {
                g_p5320_ht_id[slot] = id;
                break;
            }
            slot = (slot + 1u) & P5320_HT_MASK;
        }
    }
    g_p5320_ht_built_count = cur;
}

static uint32_t p5320_lookup_ident_ro(const WfEngine* eng, const uint8_t* name, uint32_t len)
{
    uint32_t slot = p5320_fnv1a(name, len) & P5320_HT_MASK;
    for (uint32_t p = 0u; p < 1024u; p += 1u)
    {
        const uint32_t id = g_p5320_ht_id[slot];
        if (id == 0u) return 0u;
        if (eng->ident_str_len[id] == len && memcmp(wf_ident_ptr(eng, id), name, len) == 0)
        {
            return id;
        }
        slot = (slot + 1u) & P5320_HT_MASK;
    }
    return 0u;
}

static const WfP5320FileEntry* p5320_find_file(const WfEngine* eng, uint32_t off)
{
    for (uint32_t i = 0u; i < g_p5320_file_count; i += 1u)
    {
        if (off >= g_p5320_files[i].src_start && off < g_p5320_files[i].src_end)
        {
            return &g_p5320_files[i];
        }
    }
    // Fallback: search vfs_entries and hdr_cache
    for (uint32_t i = 0u; i < eng->vfs_count; i += 1u)
    {
        const WfVfsEntry* ve = &eng->vfs_entries[i];
        if (off >= ve->src_start && off < ve->src_end)
        {
            p5320_record_file(ve->src_start, ve->src_end, (const char*)(eng->src + ve->path_off), ve->path_len);
            return &g_p5320_files[g_p5320_file_count - 1u];
        }
    }
    for (uint32_t i = 0u; i < eng->hdr_cache_count; i += 1u)
    {
        const WfHdrCacheEntry* ce = &eng->hdr_cache[i];
        if (off >= ce->src_start && off < ce->src_end)
        {
            p5320_record_file(ce->src_start, ce->src_end, (const char*)(eng->src + ce->path_off), ce->path_len);
            return &g_p5320_files[g_p5320_file_count - 1u];
        }
    }
    return NULL;
}

static const char* p5320_check_flat_struct_ro(const WfEngine* eng, uint32_t sid, uint32_t stride, uint32_t max_nf, uint32_t max_stride)
{
    if (sid == 0u || sid > eng->struct_count) return "bad_sid";
    const WfStructInfo* si = &eng->structs[sid];
    if (si->is_vector) return "is_vector";
    if (si->first_field == 0u) return "no_fields";
    if (stride == 0u || stride != si->size) return "stride_mismatch";
    if (stride > max_stride) return "stride_gt_max";
    uint32_t nf = 0u;
    uint32_t prev_end_bit = 0u;
    for (uint32_t fi = si->first_field; fi != 0u; fi = eng->struct_fields[fi].next_field)
    {
        if (nf >= max_nf) return "nf_gt_max";
        const WfStructField f = eng->struct_fields[fi];
        const uint32_t fty = f.field_type;
        if ((fty & BUSTER_WF_TY_ARRAY) != 0u) return "sub_array";
        if ((fty & BUSTER_WF_TY_STRUCT) != 0u) return "sub_struct";
        if ((fty & BUSTER_WF_TY_PTR_MASK) != 0u) return "has_ptr";
        if ((fty & BUSTER_WF_TY_FLOAT) != 0u || wf_ty_is_ldouble(fty)) return "has_float";
        if (wf_ty_is_bool(fty)) return "has_bool";
        if ((fty & (BUSTER_WF_TY_VOID | BUSTER_WF_TY_I128)) != 0u) return "has_i128_void";
        uint32_t bit_pos, bw;
        if (wf_ty_is_bitfield(fty))
        {
            bit_pos = f.byte_off * 8u + wf_ty_bf_off(fty);
            bw = wf_ty_bf_width(fty);
        }
        else
        {
            bit_pos = f.byte_off * 8u;
            bw = 8u << (fty & 3u);
        }
        if (bw == 0u) return "zero_bw";
        if (bit_pos < prev_end_bit) return "union_overlap";
        if (bit_pos + bw > stride * 8u) return "bit_oob";
        prev_end_bit = bit_pos + bw;
        nf += 1u;
    }
    if (nf == 0u) return "nf_zero";
    return "OK";
}

static uint32_t p5320_type_size_ro(const WfEngine* eng, uint32_t t)
{
    if ((t & BUSTER_WF_TY_ARRAY) != 0u)
    {
        const uint32_t aid = wf_ty_arr_id(t);
        if (aid != 0u && aid <= eng->arr_count)
        {
            const WfArrayInfo ai = eng->arr_info[aid];
            return ai.elem_count * p5320_type_size_ro(eng, ai.elem_type);
        }
        return 0u;
    }
    if ((t & BUSTER_WF_TY_PTR_MASK) != 0u) return 8u;
    if ((t & BUSTER_WF_TY_STRUCT) != 0u)
    {
        const uint32_t sid = (t & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT;
        if (sid != 0u && sid <= eng->struct_count) return eng->structs[sid].size;
        return 0u;
    }
    if (wf_ty_is_ldouble(t) || (t & BUSTER_WF_TY_I128) != 0u) return 16u;
    if ((t & BUSTER_WF_TY_FLOAT) != 0u) return wf_ty_size_log2(t) == 3u ? 8u : 4u;
    if ((t & BUSTER_WF_TY_VOID) != 0u) return 0u;
    if (wf_ty_is_bool(t)) return 1u;
    return 1u << (t & 3u);
}

static void p5320_classify_type(
    const WfEngine* eng, uint32_t gty, uint32_t written,
    const char** out_class, const char** out_reject, uint32_t* out_elem_sz, uint32_t* out_nelems)
{
    *out_class = "OTHER";
    *out_reject = "-";
    *out_elem_sz = 0u;
    *out_nelems = 0u;
    if ((gty & BUSTER_WF_TY_ARRAY) == 0u)
    {
        if ((gty & BUSTER_WF_TY_STRUCT) != 0u && (gty & BUSTER_WF_TY_PTR_MASK) == 0u)
        {
            *out_class = "SINGLE_STRUCT";
        }
        else
        {
            *out_class = "SCALAR_SINGLE";
        }
        *out_elem_sz = written;
        *out_nelems = 1u;
        return;
    }
    const uint32_t aid = wf_ty_arr_id(gty);
    if (aid == 0u || aid > eng->arr_count) return;
    const WfArrayInfo ai = eng->arr_info[aid];
    const uint32_t ety = ai.elem_type;
    const uint32_t esz = p5320_type_size_ro(eng, ety);
    *out_elem_sz = esz;
    *out_nelems = (ai.elem_count != 0u) ? ai.elem_count : (esz > 0u ? ((written + esz - 1u) / esz) : 0u);

    const bool is_plain_int = (ety & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_ARRAY | BUSTER_WF_TY_PTR_MASK |
                                      BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_VOID | BUSTER_WF_TY_BITFIELD | BUSTER_WF_TY_I128)) == 0u &&
                              !wf_ty_is_bool(ety) && !wf_ty_is_ldouble(ety);
    if (is_plain_int)
    {
        const bool uns = (ety & BUSTER_WF_TY_UNSIGNED) != 0u;
        if (esz == 1u) *out_class = uns ? "SCALAR_U8" : "SCALAR_I8";
        else if (esz == 2u) *out_class = uns ? "SCALAR_U16" : "SCALAR_I16";
        else if (esz == 4u) *out_class = uns ? "SCALAR_U32" : "SCALAR_I32";
        else if (esz == 8u) *out_class = uns ? "SCALAR_U64" : "SCALAR_I64";
        else *out_class = "SCALAR_INT_OTHER";
        return;
    }
    if ((ety & BUSTER_WF_TY_ARRAY) != 0u)
    {
        // Unwrap inner array dimension(s)
        uint32_t inner_ty = ety;
        uint32_t inner_aid = wf_ty_arr_id(inner_ty);
        if (inner_aid != 0u && inner_aid <= eng->arr_count)
        {
            const WfArrayInfo ai2 = eng->arr_info[inner_aid];
            const uint32_t sty = ai2.elem_type;
            if ((sty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_ARRAY | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_STRUCT)
            {
                const uint32_t sid = (sty & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT;
                const uint32_t ssz = p5320_type_size_ro(eng, sty);
                const char* rej = p5320_check_flat_struct_ro(eng, sid, ssz, 8u, 8u);
                if (strcmp(rej, "OK") == 0 && ai2.elem_count >= 2u && ai2.elem_count <= 16u && esz <= 128u)
                {
                    *out_class = "FLAT_STRUCT_2D";
                    *out_reject = "OK";
                    return;
                }
                const char* rej1 = p5320_check_flat_struct_ro(eng, sid, ssz, 48u, 32u);
                *out_class = "FLAT_STRUCT_2D_WIDE";
                *out_reject = strcmp(rej1, "OK") == 0 ? "inner_k_gt_16" : rej1;
                return;
            }
        }
        // Check if ND scalar int array
        uint32_t leaf = ety;
        uint32_t leaf_total = *out_nelems;
        while ((leaf & BUSTER_WF_TY_ARRAY) != 0u)
        {
            const uint32_t laid = wf_ty_arr_id(leaf);
            if (laid == 0u || laid > eng->arr_count) break;
            if (eng->arr_info[laid].elem_count != 0u) leaf_total *= eng->arr_info[laid].elem_count;
            leaf = eng->arr_info[laid].elem_type;
        }
        const bool leaf_int = (leaf & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_ARRAY | BUSTER_WF_TY_PTR_MASK |
                                       BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_VOID | BUSTER_WF_TY_BITFIELD | BUSTER_WF_TY_I128)) == 0u &&
                              !wf_ty_is_bool(leaf) && !wf_ty_is_ldouble(leaf);
        if (leaf_int)
        {
            *out_class = "SCALAR_INT_ND";
            *out_elem_sz = p5320_type_size_ro(eng, leaf);
            *out_nelems = leaf_total;
            return;
        }
        *out_class = "ARRAY_ND_OTHER";
        return;
    }
    if ((ety & BUSTER_WF_TY_PTR_MASK) != 0u)
    {
        *out_class = "PTR_ARR";
        return;
    }
    if ((ety & BUSTER_WF_TY_FLOAT) != 0u || wf_ty_is_ldouble(ety))
    {
        *out_class = "FLOAT_ARR";
        return;
    }
    if ((ety & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_ARRAY | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_STRUCT)
    {
        const uint32_t sid = (ety & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT;
        const char* rej = p5320_check_flat_struct_ro(eng, sid, esz, 48u, 32u);
        *out_reject = rej;
        if (strcmp(rej, "OK") == 0) *out_class = "FLAT_STRUCT_1D";
        else *out_class = "STRUCT_OTHER_1D";
        return;
    }
}

static void p5320_accum_slice(const WfEngine* eng, WfP5320StreamState* st, uint32_t start_t, uint32_t end_t)
{
    const WfTile* const tile = eng->tile;
    const uint8_t* const kinds = tile->kind;
    const uint32_t* const datas = tile->data;
    const uint8_t* const fmac = g_p5320_from_macro;
    for (uint32_t t = start_t; t < end_t; t += 1u)
    {
        st->exp_toks += 1u;
        if (fmac[t] != 0u) st->exp_toks_macro += 1u;
        if (kinds[t] == WF_TOK_RAW_BYTES)
        {
            const uint32_t rbi = datas[t];
            if (rbi < eng->raw_bytes_count && rbi < 16384u)
            {
                const WfRawBytes rb = eng->raw_bytes[rbi];
                const WfP5320RbMeta rbm = g_p5320_rb_meta[rbi];
                st->rb_toks += 1u;
                st->rb_elems += rb.length;
                const uint32_t sb = (rbm.src_end > rbm.src_start) ? (rbm.src_end - rbm.src_start) : 0u;
                st->rb_src_bytes += sb;
                if (rbm.is_hex) st->rb_hex_elems += rb.length;
                else st->rb_dec_elems += rb.length;
                g_p5320_tot.total_rb_toks += 1u;
                g_p5320_tot.total_rb_elems += rb.length;
                g_p5320_tot.total_rb_src_bytes += sb;
            }
        }
    }
}

static void p5320_emit_table(
    const WfEngine* eng, const WfP5320StreamState* st, uint32_t final_gty, uint32_t written,
    uint32_t rbrace_off, uint8_t rbrace_mac)
{
    if (g_p5320_fp == NULL) return;
    const char* elem_class = "OTHER";
    const char* flat_reject = "-";
    uint32_t elem_sz = 0u;
    uint32_t n_elems = 0u;
    p5320_classify_type(eng, final_gty, written, &elem_class, &flat_reject, &elem_sz, &n_elems);

    // Filter out tiny single-scalar or tiny <4-elem tables unless they have >=16 tokens or >=32 bytes
    if (n_elems < 4u && st->exp_toks < 16u && written < 32u && st->rb_elems < 4u) return;

    g_p5320_tot.total_tables_logged += 1u;
    g_p5320_tot.total_fast_decl_toks += st->toks_fast_decl;
    g_p5320_tot.total_flat_int_toks += st->toks_flat_int;
    g_p5320_tot.total_flat_struct_toks += st->toks_flat_struct;
    g_p5320_tot.total_flat_2d_toks += st->toks_flat_2d;
    g_p5320_tot.total_general_step_toks += st->toks_general_step;

    char name_buf[128];
    if (st->name_id != 0u && st->name_id <= eng->ident_count)
    {
        const uint32_t nl = eng->ident_str_len[st->name_id];
        const uint32_t cl = nl < sizeof(name_buf) - 1u ? nl : (uint32_t)(sizeof(name_buf) - 1u);
        memcpy(name_buf, wf_ident_ptr(eng, st->name_id), cl);
        name_buf[cl] = '\0';
    }
    else
    {
        snprintf(name_buf, sizeof(name_buf), "<anon>");
    }

    const WfP5320FileEntry* fl = p5320_find_file(eng, st->lbrace_off);
    const WfP5320FileEntry* fr = p5320_find_file(eng, rbrace_off);
    const bool same_file = (fl != NULL && fl == fr && st->lbrace_off < rbrace_off &&
                            st->lbrace_off >= fl->src_start && rbrace_off < fl->src_end &&
                            eng->src[st->lbrace_off] == '{' && eng->src[rbrace_off] == '}' &&
                            st->lbrace_mac == 0u);
    uint32_t line_no = 0u;
    const char* file_str = (fl != NULL) ? fl->path : "<macro_or_unknown>";
    if (fl != NULL && st->lbrace_off >= fl->src_start && st->lbrace_off < fl->src_end)
    {
        line_no = 1u;
        const uint8_t* const base = eng->src + fl->src_start;
        const uint32_t rel = st->lbrace_off - fl->src_start;
        for (uint32_t i = 0u; i < rel; i += 1u)
        {
            if (base[i] == '\n') line_no += 1u;
        }
    }

    uint32_t raw_src_bytes = 0u;
    uint32_t raw_toks = 0u;
    bool raw_brace_ok = false;
    uint32_t lines = 0u;
    uint32_t has_crlf = 0u;
    uint32_t has_hash = 0u;
    uint32_t has_splice = 0u;
    uint32_t has_comment = 0u;
    uint32_t raw_idents = 0u;
    uint32_t raw_macro_idents = 0u;
    uint32_t raw_fn_macros = 0u;
    uint32_t raw_obj_macros = 0u;
    uint32_t raw_simple_int_macros = 0u;
    uint32_t raw_enum_idents = 0u;
    uint32_t raw_other_idents = 0u;
    uint32_t raw_nums = 0u;
    uint32_t raw_hex2 = 0u;
    uint32_t raw_dec_u8 = 0u;
    uint32_t raw_neg = 0u;
    uint32_t raw_unary_plus = 0u;
    uint32_t raw_wide = 0u;
    uint32_t raw_float = 0u;
    uint32_t raw_octal = 0u;
    uint32_t raw_num_suffix = 0u;
    uint32_t raw_str_char = 0u;
    uint32_t raw_expr_ops = 0u;
    uint32_t raw_designators = 0u;
    uint32_t raw_nested_lbrace = 0u;

    if (same_file)
    {
        p5320_sync_ident_ht(eng);
        raw_src_bytes = (rbrace_off - st->lbrace_off) + 1u;
        const uint8_t* const src = eng->src;
        uint32_t p = st->lbrace_off + 1u;
        const uint32_t end = rbrace_off;
        int32_t brace_d = 1;
        bool brace_broken = false;
        bool expect_val = true;
        bool pending_neg = false;
        while (p < end)
        {
            const uint8_t c = src[p];
            if (c == ' ' || c == '\t' || c == '\v' || c == '\f') { p += 1u; continue; }
            if (c == '\r')
            {
                if (p + 1u < end && src[p + 1u] == '\n') { has_crlf += 1u; lines += 1u; p += 2u; }
                else { p += 1u; }
                continue;
            }
            if (c == '\n') { lines += 1u; p += 1u; continue; }
            if (c == '\\')
            {
                if (p + 1u < end && src[p + 1u] == '\n') { has_splice += 1u; lines += 1u; p += 2u; continue; }
                if (p + 2u < end && src[p + 1u] == '\r' && src[p + 2u] == '\n') { has_splice += 1u; has_crlf += 1u; lines += 1u; p += 3u; continue; }
                raw_expr_ops += 1u;
                p += 1u;
                continue;
            }
            if (c == '/' && p + 1u < end && src[p + 1u] == '/')
            {
                has_comment += 1u;
                p += 2u;
                while (p < end && src[p] != '\n')
                {
                    if (src[p] == '\\' && p + 1u < end && (src[p + 1u] == '\n' || (src[p + 1u] == '\r' && p + 2u < end && src[p + 2u] == '\n')))
                    {
                        has_splice += 1u;
                        if (src[p + 1u] == '\r') { has_crlf += 1u; lines += 1u; p += 3u; }
                        else { lines += 1u; p += 2u; }
                        continue;
                    }
                    p += 1u;
                }
                continue;
            }
            if (c == '/' && p + 1u < end && src[p + 1u] == '*')
            {
                has_comment += 1u;
                p += 2u;
                while (p + 1u < end && !(src[p] == '*' && src[p + 1u] == '/'))
                {
                    if (src[p] == '\r' && src[p + 1u] == '\n') { has_crlf += 1u; lines += 1u; p += 2u; continue; }
                    if (src[p] == '\n') lines += 1u;
                    p += 1u;
                }
                if (p + 1u < end) p += 2u;
                else p = end;
                continue;
            }
            if (c == '#' || (c == '%' && p + 1u < end && src[p + 1u] == ':'))
            {
                has_hash += 1u;
                raw_toks += 1u;
                p += (c == '#') ? 1u : 2u;
                while (p < end && src[p] != '\n')
                {
                    if (src[p] == '\\' && p + 1u < end && (src[p + 1u] == '\n' || (src[p + 1u] == '\r' && p + 2u < end && src[p + 2u] == '\n')))
                    {
                        has_splice += 1u;
                        if (src[p + 1u] == '\r') { has_crlf += 1u; lines += 1u; p += 3u; }
                        else { lines += 1u; p += 2u; }
                        continue;
                    }
                    p += 1u;
                }
                continue;
            }
            if (c == '"' || c == '\'')
            {
                const uint8_t q = c;
                raw_str_char += 1u;
                raw_toks += 1u;
                expect_val = false;
                pending_neg = false;
                p += 1u;
                while (p < end && src[p] != q)
                {
                    if (src[p] == '\\' && p + 1u < end)
                    {
                        if (src[p + 1u] == '\n') { has_splice += 1u; lines += 1u; p += 2u; continue; }
                        if (src[p + 1u] == '\r' && p + 2u < end && src[p + 2u] == '\n') { has_splice += 1u; has_crlf += 1u; lines += 1u; p += 3u; continue; }
                        p += 2u;
                        continue;
                    }
                    if (src[p] == '\n') lines += 1u;
                    p += 1u;
                }
                if (p < end) p += 1u;
                continue;
            }
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || c == '$')
            {
                const uint32_t s = p;
                p += 1u;
                while (p < end && (((src[p] | 0x20u) >= 'a' && (src[p] | 0x20u) <= 'z') ||
                                   (src[p] >= '0' && src[p] <= '9') || src[p] == '_' || src[p] == '$'))
                {
                    p += 1u;
                }
                const uint32_t ilen = p - s;
                raw_toks += 1u;
                raw_idents += 1u;
                expect_val = false;
                pending_neg = false;
                const uint32_t id = p5320_lookup_ident_ro(eng, src + s, ilen);
                if (id != 0u)
                {
                    const bool is_def = (((eng->is_defined_bits[id >> 6] >> (id & 63u)) & 1u) != 0u);
                    if (is_def)
                    {
                        raw_macro_idents += 1u;
                        const uint32_t mid = eng->macro_of_ident[id];
                        if (mid != 0u && mid <= eng->macro_count && eng->macros[mid].mac_kind == WF_MAC_FUNC)
                        {
                            raw_fn_macros += 1u;
                        }
                        else
                        {
                            raw_obj_macros += 1u;
                            if (mid != 0u && mid <= eng->macro_count &&
                                eng->macros[mid].mac_kind == WF_MAC_SINGLE &&
                                (eng->macros[mid].single_kind == WF_TOK_INT || eng->macros[mid].single_kind == WF_TOK_INT64))
                            {
                                raw_simple_int_macros += 1u;
                            }
                        }
                    }
                    else
                    {
                        const WfBind b = eng->binds[id];
                        if (wf_bind_is_fast(b) && wf_val_is_imm(b))
                        {
                            raw_enum_idents += 1u;
                        }
                        else
                        {
                            raw_other_idents += 1u;
                        }
                    }
                }
                else
                {
                    raw_other_idents += 1u;
                }
                continue;
            }
            if ((c >= '0' && c <= '9') || (c == '.' && p + 1u < end && src[p + 1u] >= '0' && src[p + 1u] <= '9'))
            {
                const uint32_t s = p;
                p += 1u;
                while (p < end)
                {
                    const uint8_t ch = src[p];
                    if (((ch | 0x20u) >= 'a' && (ch | 0x20u) <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '.')
                    {
                        p += 1u;
                    }
                    else if ((ch == '+' || ch == '-') && p > s &&
                             (src[p - 1u] == 'e' || src[p - 1u] == 'E' || src[p - 1u] == 'p' || src[p - 1u] == 'P'))
                    {
                        p += 1u;
                    }
                    else break;
                }
                const uint32_t nlen = p - s;
                raw_toks += 1u;
                raw_nums += 1u;
                const bool was_neg = pending_neg;
                pending_neg = false;
                expect_val = false;
                if (was_neg) raw_neg += 1u;

                // Classify literal
                bool is_hex = (nlen >= 3u && src[s] == '0' && (src[s + 1u] == 'x' || src[s + 1u] == 'X'));
                bool has_dot = false;
                bool has_exp = false;
                bool has_suf = false;
                if (is_hex)
                {
                    uint32_t hd = 0u;
                    for (uint32_t k = 2u; k < nlen; k += 1u)
                    {
                        const uint8_t ch = src[s + k];
                        if ((ch >= '0' && ch <= '9') || ((ch | 0x20u) >= 'a' && (ch | 0x20u) <= 'f'))
                        {
                            if (!has_suf && !has_dot && !has_exp) hd += 1u;
                        }
                        else if (ch == '.') has_dot = true;
                        else if (ch == 'p' || ch == 'P') has_exp = true;
                        else has_suf = true;
                    }
                    if (has_dot || has_exp) raw_float += 1u;
                    else if (has_suf) { raw_num_suffix += 1u; raw_wide += 1u; }
                    else if (hd == 2u && !was_neg) raw_hex2 += 1u;
                    else if (hd > 2u || was_neg) raw_wide += 1u;
                }
                else
                {
                    uint64_t val = 0u;
                    bool all_dig = true;
                    for (uint32_t k = 0u; k < nlen; k += 1u)
                    {
                        const uint8_t ch = src[s + k];
                        if (ch >= '0' && ch <= '9')
                        {
                            if (all_dig && val < 1000000000ULL) val = val * 10u + (uint64_t)(ch - '0');
                        }
                        else if (ch == '.') { has_dot = true; all_dig = false; }
                        else if (ch == 'e' || ch == 'E') { has_exp = true; all_dig = false; }
                        else { has_suf = true; all_dig = false; }
                    }
                    if (has_dot || has_exp) raw_float += 1u;
                    else if (has_suf) { raw_num_suffix += 1u; raw_wide += 1u; }
                    else if (src[s] == '0' && nlen > 1u) raw_octal += 1u;
                    else if (!was_neg && val <= 255u) raw_dec_u8 += 1u;
                    else raw_wide += 1u;
                }
                continue;
            }
            if (c == '{')
            {
                brace_d += 1;
                raw_nested_lbrace += 1u;
                raw_toks += 1u;
                expect_val = true;
                pending_neg = false;
                p += 1u;
                continue;
            }
            if (c == '}')
            {
                brace_d -= 1;
                if (brace_d <= 0) brace_broken = true;
                raw_toks += 1u;
                expect_val = false;
                pending_neg = false;
                p += 1u;
                continue;
            }
            if (c == ',')
            {
                raw_toks += 1u;
                expect_val = true;
                pending_neg = false;
                p += 1u;
                continue;
            }
            if (c == '-' || c == '+')
            {
                raw_toks += 1u;
                uint32_t q = p + 1u;
                while (q < end && (src[q] == ' ' || src[q] == '\t' || src[q] == '\r' || src[q] == '\n')) q += 1u;
                if (expect_val && q < end && src[q] >= '0' && src[q] <= '9')
                {
                    if (c == '-') pending_neg = true;
                    else raw_unary_plus += 1u;
                }
                else
                {
                    raw_expr_ops += 1u;
                }
                p += 1u;
                continue;
            }
            if (c == '.' || c == '[' || c == ']' || c == '=')
            {
                raw_designators += 1u;
                raw_toks += 1u;
                if (c == '=') expect_val = true;
                else expect_val = false;
                pending_neg = false;
                p += 1u;
                continue;
            }
            raw_expr_ops += 1u;
            raw_toks += 1u;
            expect_val = false;
            pending_neg = false;
            p += 1u;
        }
        raw_brace_ok = (!brace_broken && brace_d == 1);
    }

    const bool is_scalar_arr = (strncmp(elem_class, "SCALAR_", 7) == 0 && strcmp(elem_class, "SCALAR_SINGLE") != 0);
    const bool is_flat_struct = (strcmp(elem_class, "FLAT_STRUCT_1D") == 0 || strcmp(elem_class, "FLAT_STRUCT_2D") == 0 || strcmp(elem_class, "FLAT_STRUCT_2D_WIDE") == 0);
    const bool tier_a_all = is_scalar_arr && n_elems >= 32u && same_file && raw_brace_ok &&
                            st->exp_toks_macro == 0u &&
                            has_hash == 0u && has_splice == 0u && raw_idents == 0u &&
                            raw_str_char == 0u && raw_expr_ops == 0u && raw_designators == 0u && raw_float == 0u;
    const uint32_t tier_a_resid_toks = tier_a_all ? (st->exp_toks > st->rb_toks ? (st->exp_toks - st->rb_toks) : 0u) : 0u;
    const bool tier_b_macrofree = is_flat_struct && n_elems >= 32u && same_file && raw_brace_ok &&
                                  st->exp_toks_macro == 0u &&
                                  has_hash == 0u && has_splice == 0u && raw_macro_idents == 0u &&
                                  raw_str_char == 0u && raw_expr_ops == 0u && raw_designators == 0u && raw_float == 0u;
    const bool tier_b_simple_objmac = is_flat_struct && n_elems >= 32u && same_file && raw_brace_ok &&
                                      has_hash == 0u && has_splice == 0u &&
                                      raw_fn_macros == 0u && raw_macro_idents == raw_simple_int_macros &&
                                      (raw_macro_idents > 0u || st->exp_toks_macro == 0u) &&
                                      raw_str_char == 0u && raw_expr_ops == 0u && raw_designators == 0u && raw_float == 0u;

    const char* storage = st->is_local_static ? "static_local" : (st->is_static ? "static_global" : "global");

    fprintf(g_p5320_fp,
        "TABLE\t%s\t%s\t%u\t%s\t%s\t%s\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t"
        "%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t"
        "%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t"
        "%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t"
        "%u\t%u\t%u\t%u\n",
        g_p5320_unit_path, file_str, line_no, name_buf, storage, elem_class, flat_reject,
        elem_sz, n_elems, written, raw_src_bytes, raw_toks, st->exp_toks, st->exp_toks_macro,
        st->rb_toks, st->rb_elems, st->rb_src_bytes, st->rb_hex_elems, st->rb_dec_elems,
        st->toks_fast_decl, st->toks_flat_int, st->toks_flat_struct, st->toks_flat_2d, st->toks_general_step,
        (unsigned)st->lbrace_mac, (unsigned)rbrace_mac, (unsigned)same_file, (unsigned)raw_brace_ok, lines, has_crlf,
        has_hash, has_splice, has_comment, raw_idents, raw_macro_idents, raw_fn_macros,
        raw_obj_macros, raw_simple_int_macros, raw_enum_idents, raw_other_idents,
        raw_nums, raw_hex2, raw_dec_u8, raw_neg, raw_unary_plus, raw_wide, raw_float,
        raw_octal, raw_num_suffix, raw_str_char, raw_expr_ops, raw_designators, raw_nested_lbrace,
        (unsigned)tier_a_all, tier_a_resid_toks, (unsigned)tier_b_macrofree, (unsigned)tier_b_simple_objmac);
}

#endif // BUSTER_WF_CENSUS_5320
#endif // BUSTER_WF_PROBE_5320_H
