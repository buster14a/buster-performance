// Throwaway M0 real-engine census report + real sqlite3 stream dumper (never committed to buster/main).
#pragma once

static void m0_mark_type_rec(const WfEngine* eng, uint32_t ty, WfTypeCode code, uint32_t depth)
{
    if (depth > 32u) return;
    if ((code & BUSTER_WF_TYPE_ROW) != 0u)
    {
        uint32_t rnum = code & BUSTER_WF_TYPE_NUMBER_MASK;
        if (rnum > 0u && rnum <= eng->type_row_count)
        {
            if (rnum < g_m0.used_rows_cap && g_m0.used_rows[rnum]) return;
            m0_mark_bit(&g_m0.used_rows, &g_m0.used_rows_cap, rnum);
            const WfTypeRow* r = &eng->types->slots[rnum].row;
            if (r->kind == WF_ROW_ARRAY && r->number > 0u && r->number <= eng->arr_count)
                m0_mark_bit(&g_m0.used_arrs, &g_m0.used_arrs_cap, r->number);
            if (r->kind == WF_ROW_FUNCTION && r->number > 0u && r->number <= eng->arr_count)
            {
                m0_mark_bit(&g_m0.used_arrs, &g_m0.used_arrs_cap, r->number);
                uint32_t sigi = eng->arr_info[r->number].elem_stride;
                if (sigi > 0u && sigi <= eng->fn_sig_count)
                    m0_mark_bit(&g_m0.used_fnsigs, &g_m0.used_fnsigs_cap, sigi);
            }
            if (r->kind == WF_ROW_POINTER) g_m0.used_ptr_count++;
            if (r->kind == WF_ROW_QUALIFIED || r->kind == WF_ROW_ATOMIC) g_m0.used_qual_count++;
            if (r->of_word != 0u || r->of_code != 0u)
                m0_mark_type_rec(eng, r->of_word, r->of_code, depth + 1u);
            return;
        }
    }
    uint32_t ptr_lv = (ty & BUSTER_WF_TY_PTR_MASK) >> BUSTER_WF_TY_PTR_SHIFT;
    if (ptr_lv > 0u) g_m0.used_ptr_count++;
    if ((ty & BUSTER_WF_TY_ARRAY) != 0u)
    {
        uint32_t aid = (ty & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT;
        if (aid > 0u && aid <= eng->arr_count)
        {
            if (!(aid < g_m0.used_arrs_cap && g_m0.used_arrs[aid]))
            {
                m0_mark_bit(&g_m0.used_arrs, &g_m0.used_arrs_cap, aid);
                const WfArrayInfo* ai = &eng->arr_info[aid];
                m0_mark_type_rec(eng, ai->elem_type, 0u, depth + 1u);
                if (ai->elem_count == BUSTER_WF_FN_TYPE_MARK && ai->elem_stride > 0u && ai->elem_stride <= eng->fn_sig_count)
                {
                    m0_mark_bit(&g_m0.used_fnsigs, &g_m0.used_fnsigs_cap, ai->elem_stride);
                    const WfFnSig* sig = &eng->fn_sigs[ai->elem_stride];
                    uint32_t np = sig->nparams < BUSTER_WF_SIG_INLINE_PARAMS ? sig->nparams : BUSTER_WF_SIG_INLINE_PARAMS;
                    for (uint32_t k = 0u; k < np; k++)
                        m0_mark_type_rec(eng, sig->param_words[k] & BUSTER_WF_TY_MASK, 0u, depth + 1u);
                }
            }
        }
        return;
    }
    if ((ty & BUSTER_WF_TY_STRUCT) != 0u)
    {
        uint32_t sid = (ty & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT;
        if (sid > 0u && sid <= eng->struct_count)
        {
            if (sid < g_m0.used_structs_cap && g_m0.used_structs[sid]) return;
            m0_mark_bit(&g_m0.used_structs, &g_m0.used_structs_cap, sid);
            const WfStructInfo* si = &eng->structs[sid];
            uint32_t fi = si->first_field;
            uint32_t guard = 0u;
            while (fi != 0u && fi <= eng->struct_field_count && guard++ < 4096u)
            {
                const WfStructField* sf = &eng->struct_fields[fi];
                WfTypeCode fc = (WfTypeCode)((sf->bf_meta >> 16) & 0x7fffu);
                m0_mark_type_rec(eng, sf->field_type, fc, depth + 1u);
                fi = sf->next_field;
            }
        }
        return;
    }
    // Base scalar type
    uint32_t bbit = (ty & 0x1fu);
    g_m0.used_base_mask |= (1u << bbit);
}

static void m0_write_bin(const char* dir, const char* name, const void* buf, size_t bytes)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    FILE* fp = fopen(path, "wb");
    if (fp)
    {
        if (bytes) (void)fwrite(buf, 1u, bytes, fp);
        fclose(fp);
    }
}

static void m0_read_smaps(uint64_t* rss_kb, uint64_t* huge_kb)
{
    *rss_kb = 0u;
    *huge_kb = 0u;
    FILE* fp = fopen("/proc/self/smaps_rollup", "r");
    if (!fp) return;
    char line[256];
    while (fgets(line, sizeof(line), fp))
    {
        unsigned long long v = 0;
        if (sscanf(line, "Rss: %llu kB", &v) == 1) *rss_kb = v;
        else if (sscanf(line, "AnonHugePages: %llu kB", &v) == 1) *huge_kb = v;
    }
    fclose(fp);
}

static void m0_finish_and_report(const WfEngine* eng, uint32_t eh_fdes)
{
    const char* out_path = getenv("M0_CENSUS_OUT");
    if (!out_path || !out_path[0]) return;

    // 1. Build per-file newline index: file 0 = main source [0..src_len), files 1.. = vfs_entries
    uint32_t nfiles = 1u + eng->vfs_count;
    M0FileNL* files = (M0FileNL*)calloc(nfiles, sizeof(M0FileNL));
    m0_build_file_nl(&files[0], eng->src_arena, 0u, (uint32_t)eng->src_len);
    uint64_t hdr_bytes = 0u;
    for (uint32_t i = 0u; i < eng->vfs_count; i++)
    {
        const WfVfsEntry* ve = &eng->vfs_entries[i];
        m0_build_file_nl(&files[1u + i], eng->src_arena, ve->src_start, ve->src_end);
        if (ve->src_end > ve->src_start) hdr_bytes += (ve->src_end - ve->src_start);
    }

    // 2. Extract exact real-engine line-table rows from g_m0.mops
    uint32_t mn = g_m0.mop_n;
    uint32_t* r_off = (uint32_t*)malloc((size_t)(mn + 1u) * sizeof(uint32_t));
    uint32_t* r_pos = (uint32_t*)malloc((size_t)(mn + 1u) * sizeof(uint32_t));
    uint32_t* r_file = (uint32_t*)malloc((size_t)(mn + 1u) * sizeof(uint32_t));
    uint32_t* r_line = (uint32_t*)malloc((size_t)(mn + 1u) * sizeof(uint32_t));
    uint32_t* r_col = (uint32_t*)malloc((size_t)(mn + 1u) * sizeof(uint32_t));
    uint32_t* r_mop = (uint32_t*)malloc((size_t)(mn + 1u) * sizeof(uint32_t));
    uint8_t*  r_fl = (uint8_t*)malloc((size_t)(mn + 1u));
    uint8_t*  r_at_lbl = (uint8_t*)malloc((size_t)(mn + 1u));
    uint8_t*  r_mark = (uint8_t*)calloc((size_t)(mn + 1u), 1u);

    uint32_t nrows = 0u;
    uint32_t total_insns = 0u, total_lbls = 0u, total_brs = 0u;
    uint32_t prev_pos = UINT32_MAX;
    uint8_t  pending_lbl = 0u;
    uint32_t max_lbl_id = 0u;

    for (uint32_t i = 0u; i < mn; i++)
    {
        const M0EncMop* m = &g_m0.mops[i];
        if (m->is_lbl)
        {
            total_lbls++;
            pending_lbl = 1u;
            if (m->arg > max_lbl_id) max_lbl_id = m->arg;
            continue;
        }
        if (m->is_br)
        {
            total_brs++;
            uint32_t lid = m->arg & 0x7fffffffu;
            if (lid > max_lbl_id) max_lbl_id = lid;
        }
        if (m->len == 0u) continue;
        total_insns++;
        uint32_t pos = (m->flags & M0_DBG_LINE_ZERO) ? 0u : m->pos;
        uint8_t fl = m->flags;
        bool force = pending_lbl || ((fl & (M0_DBG_PROLOGUE_END | M0_DBG_EPILOGUE_BEG)) != 0u);
        if (pos != prev_pos || force)
        {
            r_off[nrows] = m->text_off;
            r_pos[nrows] = pos;
            r_fl[nrows] = fl;
            r_at_lbl[nrows] = pending_lbl;
            r_mop[nrows] = i;
            m0_resolve_pos(files, nfiles, pos, &r_file[nrows], &r_line[nrows], &r_col[nrows]);
            nrows++;
            prev_pos = pos;
            pending_lbl = 0u;
        }
    }

    // 2b. 4-rule statement marking (matching clang 23 / design doc)
    uint64_t mark_r1 = 0u, mark_r2 = 0u, mark_r3 = 0u, mark_r4 = 0u, unmarked = 0u;
    uint32_t last_nonzero_line = 0u;
    uint32_t last_nonzero_file = 0u;
    uint32_t cand_count = 0u;
    uint32_t* lbl_to_row = (uint32_t*)calloc((size_t)(max_lbl_id + 2u), sizeof(uint32_t)); // stores row+1
    for (uint32_t r = 0u; r < nrows; r++)
    {
        if (r_line[r] == 0u)
        {
            r_mark[r] = 0u;
            mark_r4++;
        }
        else if (r_line[r] != last_nonzero_line || r_file[r] != last_nonzero_file)
        {
            r_mark[r] = 1u;
            mark_r1++;
            last_nonzero_line = r_line[r];
            last_nonzero_file = r_file[r];
        }
        else if ((r_fl[r] & M0_DBG_PROLOGUE_END) != 0u)
        {
            r_mark[r] = 1u;
            mark_r2++;
        }
        else if (r_at_lbl[r])
        {
            // Candidate for rule 3: record all immediately preceding labels
            cand_count++;
            uint32_t mi = r_mop[r];
            while (mi > 0u)
            {
                mi--;
                if (g_m0.mops[mi].is_lbl)
                {
                    if (g_m0.mops[mi].arg <= max_lbl_id)
                        lbl_to_row[g_m0.mops[mi].arg] = r + 1u;
                }
                else if (g_m0.mops[mi].len != 0u)
                    break;
            }
            // Fallthrough from line 0 also marks it
            if (r > 0u && r_line[r - 1u] == 0u)
            {
                r_mark[r] = 1u;
                mark_r3++;
            }
        }
    }
    uint64_t reached_jumps = 0u;
    for (uint32_t i = 0u; i < mn; i++)
    {
        if (!g_m0.mops[i].is_br) continue;
        uint32_t lid = g_m0.mops[i].arg & 0x7fffffffu;
        if (lid <= max_lbl_id && lbl_to_row[lid] != 0u)
        {
            reached_jumps++;
            uint32_t rr = lbl_to_row[lid] - 1u;
            if (!r_mark[rr])
            {
                uint32_t jf, jl, jc;
                uint32_t jpos = (g_m0.mops[i].flags & M0_DBG_LINE_ZERO) ? 0u : g_m0.mops[i].pos;
                m0_resolve_pos(files, nfiles, jpos, &jf, &jl, &jc);
                if (jl != r_line[rr] || jf != r_file[rr])
                {
                    r_mark[rr] = 1u;
                    mark_r3++;
                }
            }
        }
    }
    for (uint32_t r = 0u; r < nrows; r++)
    {
        if (r_line[r] != 0u && !r_mark[r]) unmarked++;
    }

    // 2c. Sensitivity: plain-local-read folding (fallback trade)
    uint32_t* rf_off = (uint32_t*)malloc((size_t)(nrows + 1u) * sizeof(uint32_t));
    uint32_t* rf_file = (uint32_t*)malloc((size_t)(nrows + 1u) * sizeof(uint32_t));
    uint32_t* rf_line = (uint32_t*)malloc((size_t)(nrows + 1u) * sizeof(uint32_t));
    uint32_t* rf_col = (uint32_t*)malloc((size_t)(nrows + 1u) * sizeof(uint32_t));
    uint8_t*  rf_fl = (uint8_t*)malloc((size_t)(nrows + 1u));
    uint8_t*  rf_mark = (uint8_t*)malloc((size_t)(nrows + 1u));
    uint32_t nrows_fold = 0u;
    uint32_t rows_stmt_only = 0u;
    for (uint32_t r = 0u; r < nrows; r++)
    {
        if (r_mark[r] || (r_fl[r] & (M0_DBG_PROLOGUE_END | M0_DBG_EPILOGUE_BEG)) != 0u) rows_stmt_only++;
        bool fold = ((r_fl[r] & M0_DBG_PLAIN_LOCAL) != 0u) && !r_mark[r] &&
                    ((r_fl[r] & (M0_DBG_PROLOGUE_END | M0_DBG_EPILOGUE_BEG)) == 0u) &&
                    (r + 1u < nrows && r_line[r + 1u] == r_line[r] && r_file[r + 1u] == r_file[r]);
        if (!fold)
        {
            rf_off[nrows_fold] = r_off[r];
            rf_file[nrows_fold] = r_file[r];
            rf_line[nrows_fold] = r_line[r];
            rf_col[nrows_fold] = r_col[r];
            rf_fl[nrows_fold] = r_fl[r];
            rf_mark[nrows_fold] = r_mark[r];
            nrows_fold++;
        }
    }

    // 2d. Line-program packer sweep across (line_base, line_range) + 1B/2B advance_line
    M0PackStats pk_base  = m0_pack_line_prog(r_off, r_file, r_line, r_col, r_fl, r_mark, nrows, eng->text_used, -3, 14, false);
    M0PackStats pk_m3_14 = m0_pack_line_prog(r_off, r_file, r_line, r_col, r_fl, r_mark, nrows, eng->text_used, -3, 14, true);
    M0PackStats pk_m2_12 = m0_pack_line_prog(r_off, r_file, r_line, r_col, r_fl, r_mark, nrows, eng->text_used, -2, 12, true);
    M0PackStats pk_m1_10 = m0_pack_line_prog(r_off, r_file, r_line, r_col, r_fl, r_mark, nrows, eng->text_used, -1, 10, true);
    M0PackStats pk_m1_8  = m0_pack_line_prog(r_off, r_file, r_line, r_col, r_fl, r_mark, nrows, eng->text_used, -1, 8,  true);
    M0PackStats pk_0_8   = m0_pack_line_prog(r_off, r_file, r_line, r_col, r_fl, r_mark, nrows, eng->text_used,  0, 8,  true);
    M0PackStats pk_fold  = m0_pack_line_prog(rf_off, rf_file, rf_line, rf_col, rf_fl, rf_mark, nrows_fold, eng->text_used, -1, 10, true);

    // 2e. Window rounds in lines() (16-block vs 32-block vs cached-base 32-block)
    uint64_t win16_rounds = 0u, win32_rounds = 0u, win32_reloads = 0u;
    uint32_t cached_base = UINT32_MAX;
    for (uint32_t i = 0u; i < nrows; i += 16u)
    {
        uint32_t cnt = (nrows - i < 16u) ? (nrows - i) : 16u;
        // 16-block (back 4)
        uint32_t rem = (1u << cnt) - 1u;
        while (rem)
        {
            uint32_t f = (uint32_t)__builtin_ctz(rem);
            uint32_t blk = r_pos[i + f] >> 6;
            uint32_t base = blk < 4u ? 0u : (blk - 4u);
            for (uint32_t j = 0u; j < cnt; j++)
                if (((rem >> j) & 1u) && (r_pos[i + j] >> 6) >= base && (r_pos[i + j] >> 6) < base + 16u)
                    rem &= ~(1u << j);
            win16_rounds++;
        }
        // 32-block (back 8) + cached base check
        rem = (1u << cnt) - 1u;
        while (rem)
        {
            if (cached_base != UINT32_MAX)
            {
                uint32_t hit = 0u;
                for (uint32_t j = 0u; j < cnt; j++)
                    if (((rem >> j) & 1u) && (r_pos[i + j] >> 6) >= cached_base && (r_pos[i + j] >> 6) < cached_base + 32u)
                        hit |= (1u << j);
                if (hit == rem) { rem = 0u; win32_rounds++; break; }
            }
            uint32_t f = (uint32_t)__builtin_ctz(rem);
            uint32_t blk = r_pos[i + f] >> 6;
            uint32_t base = blk < 8u ? 0u : (blk - 8u);
            cached_base = base;
            win32_reloads++;
            for (uint32_t j = 0u; j < cnt; j++)
                if (((rem >> j) & 1u) && (r_pos[i + j] >> 6) >= base && (r_pos[i + j] >> 6) < base + 32u)
                    rem &= ~(1u << j);
            win32_rounds++;
        }
    }

    // 3. Globals, symbols, M5 .eh_frame delta, and used types from globals
    uint64_t globals_def = 0u, globals_static = 0u, globals_tls = 0u, globals_named_sec = eng->sec_obj_count, globals_alias = eng->sym_alias_count;
    uint64_t m5_eh_delta = 0u;
    uint64_t funcs_gt_2mib = 0u;
    for (uint32_t si = 1u; si < eng->sym_count; si++)
    {
        const WfObjSym* s = &eng->syms[si];
        uint8_t stype = wf_sym_type(s);
        if (s->shndx != SHN_UNDEF)
        {
            if (stype == STT_OBJECT || stype == STT_TLS)
            {
                globals_def++;
                if (s->bind == STB_LOCAL) globals_static++;
                if (stype == STT_TLS) globals_tls++;
            }
            else if (stype == STT_FUNC && s->shndx == BUSTER_WF_SH_TEXT && s->size > 0u)
            {
                if (s->value >= (2u << 20)) funcs_gt_2mib++;
                // Estimate M5 epilogue CFI delta for this function:
                // prologue ends at 5 + 2*assigned; epilogue ret is at size - 1.
                // Check prologue bytes directly just like wf_eh_frame_measure!
                const uint8_t* fn = eng->text + s->value;
                uint32_t assigned = 0u;
                static const uint8_t pat[15] = { 0x40,0x55,0x48,0x89,0xe5, 0x40,0x53, 0x41,0x55, 0x41,0x56, 0x41,0x57, 0x41,0x54 };
                if (s->size >= 7u && memcmp(fn, pat, 5u) == 0)
                {
                    for (uint32_t k = 0u; k < 5u && 5u + 2u * k + 2u <= s->size; k++)
                    {
                        if (fn[5u + 2u * k] == pat[5u + 2u * k] && fn[5u + 2u * k + 1u] == pat[5u + 2u * k + 1u])
                            assigned++;
                        else
                            break;
                    }
                }
                uint32_t prolog_end = 5u + 2u * assigned;
                uint32_t delta = (s->size > prolog_end + 1u) ? (s->size - 1u - prolog_end) : 1u;
                uint32_t adv_b = (delta <= 63u) ? 1u : (delta <= 255u ? 2u : (delta <= 65535u ? 3u : 5u));
                // DW_CFA_def_cfa rsp,8 (3B) + DW_CFA_restore rbp (1B) + assigned * DW_CFA_restore (assigned B)
                uint32_t epi_cfi = adv_b + 3u + 1u + assigned;
                uint32_t old_cfi = (assigned == 0u ? 8u : (9u + 2u * assigned));
                uint32_t old_rec = (17u + old_cfi + 3u) & ~3u;
                uint32_t new_rec = (17u + old_cfi + epi_cfi + 3u) & ~3u;
                m5_eh_delta += (new_rec - old_rec);
            }
        }
    }
    // Add realigned stub + rbx borrow M5 overhead (~24 B per realigned fn, ~16 B per borrow)
    m5_eh_delta += (uint64_t)eng->realign_fn_count * 24u + (g_m0.rbx_borrows_cpuid + g_m0.rbx_borrows_cx16) * 16u;

    // 4. Declared vs Used Types + Type DIE byte sizes (ref4 vs ref2)
    uint64_t decl_typedefs = 0u, decl_enums = 0u;
    for (uint32_t id = 1u; id <= eng->ident_count; id++)
    {
        const uint8_t sk = wf_bind_sym_kind(eng->binds[id]);
        if (sk == WF_SYM_TYPEDEF) decl_typedefs++;
        if (sk == WF_SYM_GLOBAL_DATA || sk == WF_SYM_GLOBAL_RODATA || sk == WF_SYM_GLOBAL_BSS ||
            sk == WF_SYM_TLS || sk == WF_SYM_FUNC)
        {
            // Mark global types for defined symbols
            uint32_t sym = eng->ident_sym_idx[id];
            if (sym > 0u && sym < eng->sym_count && eng->syms[sym].shndx != SHN_UNDEF)
                m0_mark_type_rec(eng, wf_val_type(eng->binds[id]), eng->ident_ty_extra[id], 0u);
        }
    }
    uint64_t used_structs = 0u, used_fields = 0u, used_bitfields = 0u, used_enums = 0u, used_typedefs = 0u, used_arrs = 0u, used_fnsigs = 0u;
    uint64_t decl_fields = eng->struct_field_count, decl_bitfields = 0u;
    for (uint32_t fi = 1u; fi <= eng->struct_field_count; fi++)
        if (((eng->struct_fields[fi].bf_meta >> 8) & 0xffu) != 0u) decl_bitfields++;
    for (uint32_t r = 1u; r <= eng->type_row_count; r++)
    {
        if (eng->types->slots[r].row.kind == WF_ROW_ENUM)
        {
            decl_enums++;
            if (r < g_m0.used_rows_cap && g_m0.used_rows[r]) used_enums++;
        }
    }
    uint64_t type_name_bytes = 0u;
    for (uint32_t s = 1u; s <= eng->struct_count; s++)
    {
        if (s < g_m0.used_structs_cap && g_m0.used_structs[s])
        {
            used_structs++;
            type_name_bytes += 12u; // avg struct tag name + NUL
            uint32_t fi = eng->structs[s].first_field;
            uint32_t guard = 0u;
            while (fi != 0u && fi <= eng->struct_field_count && guard++ < 4096u)
            {
                used_fields++;
                const WfStructField* sf = &eng->struct_fields[fi];
                if (((sf->bf_meta >> 8) & 0xffu) != 0u) used_bitfields++;
                if (sf->field_id > 0u && sf->field_id <= eng->ident_count)
                    type_name_bytes += eng->ident_str_len[sf->field_id] + 1u;
                fi = sf->next_field;
            }
        }
    }
    for (uint32_t a = 1u; a <= eng->arr_count; a++)
        if (a < g_m0.used_arrs_cap && g_m0.used_arrs[a]) used_arrs++;
    for (uint32_t f = 1u; f <= eng->fn_sig_count; f++)
        if (f < g_m0.used_fnsigs_cap && g_m0.used_fnsigs[f]) used_fnsigs++;
    for (uint32_t id = 1u; id <= eng->ident_count; id++)
        if (id < g_m0.used_typedefs_cap && g_m0.used_typedefs[id])
        {
            used_typedefs++;
            type_name_bytes += eng->ident_str_len[id] + 1u;
        }
    uint64_t used_base = (uint64_t)__builtin_popcount(g_m0.used_base_mask);
    // Estimate used enumerators proportionally (enums with constants)
    uint64_t used_enum_consts = (decl_enums > 0u) ? ((eng->enum_const_count * used_enums + decl_enums - 1u) / decl_enums) : 0u;
    uint64_t type_ref_count = used_fields + used_enums + used_typedefs + g_m0.used_ptr_count + g_m0.used_qual_count + used_arrs + used_fnsigs * 3u;
    // Type DIE byte sizes:
    // Base: ~10B; Struct: 6B+name+end; Member: (ref+line+off+1B)+name; Typedef: (ref+line+1B)+name;
    // Ptr/Qual: (1+ref)B; Array: (1+ref+6B); Enum: (1+ref+line+1B+name+end) + consts*(1+2+10B); FnType: (1+ref+params*(1+ref)+1B)
    uint64_t type_bytes_ref4 = used_base * 10u + used_structs * 8u + used_fields * 10u + used_bitfields * 3u +
                               used_typedefs * 8u + g_m0.used_ptr_count * 5u + g_m0.used_qual_count * 5u +
                               used_arrs * 11u + used_enums * 10u + used_enum_consts * 14u +
                               used_fnsigs * 16u + type_name_bytes;
    uint64_t type_bytes_ref2 = type_bytes_ref4 - (type_ref_count * 2u) - ((used_structs + used_fields + used_typedefs + used_enums) * 1u);
    bool types_fit_64k = (64u + type_bytes_ref2) < 65536u;

    // 5. Inline string bytes vs unique string bytes across all events + globals
    uint64_t inline_name_bytes = type_name_bytes;
    uint64_t unique_name_count = 0u, unique_name_bytes = 0u;
    uint8_t* seen_id = (uint8_t*)calloc((size_t)(eng->ident_count + 2u), 1u);
    uint64_t decl_line_1b = 0u, decl_line_2b = 0u, decl_line_u16 = 0u, decl_line_3b = 0u;
    uint64_t names_ge64 = 0u;
    uint32_t* ev_lines = (uint32_t*)calloc((size_t)(g_m0.ev_n + 1u), sizeof(uint32_t));
    for (uint32_t e = 0u; e < g_m0.ev_n; e++)
    {
        uint32_t nid = g_m0.evs[e].name_id;
        if (nid > 0u && nid <= eng->ident_count)
        {
            uint32_t nl = eng->ident_str_len[nid];
            inline_name_bytes += nl + 1u;
            if (nl >= 64u) names_ge64++;
            if (!seen_id[nid]) { seen_id[nid] = 1u; unique_name_count++; unique_name_bytes += nl + 1u; }
        }
        if (g_m0.evs[e].kind != 5u && g_m0.evs[e].kind != 6u)
        {
            uint32_t ef, el, ec;
            m0_resolve_pos(files, nfiles, g_m0.evs[e].pos, &ef, &el, &ec);
            ev_lines[e] = el;
            if (el < 128u) decl_line_1b++;
            else if (el < 16384u) decl_line_2b++;
            else if (el < 65536u) decl_line_u16++;
            else decl_line_3b++;
        }
    }
    // Count globals names too
    for (uint32_t id = 1u; id <= eng->ident_count; id++)
    {
        uint32_t sym = eng->ident_sym_idx[id];
        if (sym > 0u && sym < eng->sym_count && eng->syms[sym].shndx != SHN_UNDEF)
        {
            uint8_t st = wf_sym_type(&eng->syms[sym]);
            if (st == STT_OBJECT || st == STT_TLS)
            {
                uint32_t nl = eng->ident_str_len[id];
                inline_name_bytes += nl + 1u;
                if (nl >= 64u) names_ge64++;
                if (!seen_id[id]) { seen_id[id] = 1u; unique_name_count++; unique_name_bytes += nl + 1u; }
            }
        }
    }

    // 6. Exact DWARF 5 total bytes: Baseline design vs Cheapest Lossless Compact design
    uint64_t n_loclists = g_m0.params_p_reg + g_m0.params_p_mem + g_m0.locals_reg;
    uint64_t n_rnglists = g_m0.funcs_def + g_m0.scopes_nonempty;
    uint64_t n_events_typed = g_m0.funcs_def + g_m0.params_total + g_m0.locals_total + globals_def;
    uint64_t n_addr_slots = globals_def - globals_tls + g_m0.goto_labels;
    uint64_t n_dbg_relocs = 9u + n_addr_slots;

    // Baseline (.debug_info): CU hdr (64B) + types(ref4) + funcs(13B) + P_REG/P_MEM/L_REG(11B) + P_STK/L_MEM(13B) + OPEN(4B) + CLOSE(1B) + globals(12B) + labels(6B) + names
    uint64_t info_base = 64u + type_bytes_ref4 + g_m0.funcs_def * 13u + n_loclists * 11u +
                         (g_m0.params_p_stk + g_m0.locals_mem) * 13u + g_m0.scopes_nonempty * 5u +
                         g_m0.funcs_def * 1u + globals_def * 12u + g_m0.goto_labels * 6u + (inline_name_bytes - type_name_bytes);
    uint64_t loc_base = n_loclists ? (12u + n_loclists * 4u + g_m0.params_p_reg * 19u + g_m0.params_p_mem * 22u + g_m0.locals_reg * 10u) : 0u;
    uint64_t rng_base = n_rnglists ? (12u + n_rnglists * 4u + n_rnglists * 8u) : 0u;
    uint64_t addr_bytes = n_addr_slots ? (8u + n_addr_slots * 8u) : 0u;
    uint64_t aranges_bytes = (eng->text_used > 0u) ? 48u : 0u;
    uint64_t abbrev_bytes = 320u;
    uint64_t used_files = 1u;
    if (nfiles > 1u && nrows > 0u)
    {
        uint8_t* fseen = (uint8_t*)calloc((size_t)(nfiles + 2u), 1u);
        used_files = 0u;
        for (uint32_t r = 0u; r < nrows; r++)
        {
            uint32_t fid = r_file[r] ? r_file[r] : 1u;
            if (fid <= nfiles && !fseen[fid]) { fseen[fid] = 1u; used_files++; }
        }
        if (used_files == 0u) used_files = 1u;
        free(fseen);
    }
    uint64_t line_hdr_bytes = 64u + used_files * 32u;
    uint64_t rela_dbg_bytes = n_dbg_relocs * 24u;
    uint64_t shdr_dbg_bytes = 9u * 64u + 160u; // ~9 sections + shstrtab names
    uint64_t dbg_total_base = info_base + loc_base + rng_base + addr_bytes + aranges_bytes + abbrev_bytes +
                              line_hdr_bytes + pk_base.bytes + rela_dbg_bytes + shdr_dbg_bytes;

    // Compact Lossless savings:
    // - DW_FORM_ref2 if types fit in 64 KiB (-2B per typed DIE + type_bytes_ref4->ref2)
    uint64_t save_ref2 = types_fit_64k ? ((type_bytes_ref4 - type_bytes_ref2) + n_events_typed * 2u) : 0u;
    // - Minimal ULEB128 for loclistx & rnglistx (1B if <128, 2B if <16384, vs 3B in baseline)
    uint64_t loc_idx_b = 0u, rng_idx_b = 0u;
    for (uint64_t k = 0u; k < n_loclists; k++) loc_idx_b += m0_uleb_len((uint32_t)k);
    for (uint64_t k = 0u; k < n_rnglists; k++) rng_idx_b += m0_uleb_len((uint32_t)k);
    uint64_t save_idx = (n_loclists * 3u - loc_idx_b) + (n_rnglists * 3u - rng_idx_b);
    // - Minimal ULEB128 for decl_line (1B < 128, 2B < 16384, 3B >= 16384 vs 3B)
    uint64_t save_dline = decl_line_1b * 2u + decl_line_2b * 1u;
    // - Minimal SLEB128 for DW_OP_fbreg (s1 saves 2B, s2 saves 1B vs s3)
    uint64_t save_fbreg = g_m0.fbreg_s1 * 2u + g_m0.fbreg_s2 * 1u;
    // - Minimal ULEB128 for offset_pair in .debug_loclists & .debug_rnglists (small units < 16 KiB text save 2-4B per pair!)
    uint64_t save_pairs = 0u;
    if (eng->text_used < 16384u)
    {
        uint32_t pb = (eng->text_used < 128u) ? 1u : 2u;
        uint64_t pair_save = (3u - pb) * 2u;
        save_pairs = (n_rnglists + g_m0.params_p_reg * 2u + g_m0.params_p_mem * 2u + g_m0.locals_reg) * pair_save;
    }
    // - Best lossless .debug_line bytes across swept (line_base, line_range) + 1B advance_line
    uint64_t best_line = pk_m1_10.bytes;
    if (pk_m1_8.bytes < best_line) best_line = pk_m1_8.bytes;
    if (pk_m2_12.bytes < best_line) best_line = pk_m2_12.bytes;
    if (pk_m3_14.bytes < best_line) best_line = pk_m3_14.bytes;
    if (pk_0_8.bytes < best_line) best_line = pk_0_8.bytes;
    uint64_t save_line = (pk_base.bytes > best_line) ? (pk_base.bytes - best_line) : 0u;
    uint64_t dbg_total_compact = dbg_total_base - save_ref2 - save_idx - save_dline - save_fbreg - save_pairs - save_line;

    // 7. Memory / hugepage slack
    uint64_t rss_kb = 0u, huge_kb = 0u;
    m0_read_smaps(&rss_kb, &huge_kb);
    struct rusage ru;
    memset(&ru, 0, sizeof(ru));
    (void)getrusage(RUSAGE_SELF, &ru);

    // 8. Emit single TSV row to M0_CENSUS_OUT
    FILE* fp = fopen(out_path, "a");
    if (fp)
    {
        fprintf(fp,
            "%s\t"                                                              // 1: unit
            "%u\t%llu\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t"                // 9: src..lazy_esc (10)
            "%u\t%u\t%u\t%u\t%u\t%llu\t%u\t%llu\t%llu\t"                        // 9: mops..cx16 (19)
            "%u\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%u\t%llu\t"              // 10: rows..reached_jmps (29)
            "%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t"                        // 7: line_base..line_fold (36)
            "%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t"                  // 8: alone_base..alone_m1_8 (44)
            "%llu\t%llu\t%llu\t"                                                // 3: win16..win32_rld (47)
            "%llu\t%llu\t%llu\t%llu\t%llu\t"                                    // 5: funcs_def..names_ge64 (52)
            "%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t"                  // 8: params_tot..l_vla (60)
            "%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t"                  // 8: fb_s1..goto_lbls (68)
            "%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%u\t"                          // 7: decl_structs..types_fit_64k (75)
            "%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t"                            // 7: plain_obj..dbg_compact (82)
            "%llu\t%llu\t%llu\t"                                                // 3: inline_name..uniq_name_b (85)
            "%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%ld\n",                        // 7: hot_slab..minflt (92)
            g_m0.unit_path ? g_m0.unit_path : "unit",
            (uint32_t)eng->src_len, (unsigned long long)hdr_bytes, eng->vfs_count,
            (unsigned long long)g_m0.toks_lexed, (unsigned long long)g_m0.special_nonpos_toks,
            (unsigned long long)g_m0.line_directives,
            (unsigned long long)g_m0.lazy_toks_total, (unsigned long long)g_m0.lazy_toks_fit_s8, (unsigned long long)g_m0.lazy_toks_escape,
            mn, total_insns, eng->text_used, total_lbls, total_brs,
            (unsigned long long)g_m0.switch_tables, eng->realign_fn_count,
            (unsigned long long)g_m0.rbx_borrows_cpuid, (unsigned long long)g_m0.rbx_borrows_cx16,
            nrows, nrows_fold, rows_stmt_only,
            (unsigned long long)mark_r1, (unsigned long long)mark_r2, (unsigned long long)mark_r3,
            (unsigned long long)mark_r4, (unsigned long long)unmarked, cand_count, (unsigned long long)reached_jumps,
            (unsigned long long)pk_base.bytes, (unsigned long long)pk_m3_14.bytes, (unsigned long long)pk_m2_12.bytes,
            (unsigned long long)pk_m1_10.bytes, (unsigned long long)pk_m1_8.bytes, (unsigned long long)pk_0_8.bytes,
            (unsigned long long)pk_fold.bytes,
            (unsigned long long)pk_base.alone_total, (unsigned long long)pk_base.alone_far_addr,
            (unsigned long long)pk_base.alone_col_gt127, (unsigned long long)pk_base.alone_far_line,
            (unsigned long long)pk_base.alone_both_toggle, (unsigned long long)pk_base.alone_file_change,
            (unsigned long long)pk_m1_10.alone_total, (unsigned long long)pk_m1_8.alone_total,
            (unsigned long long)win16_rounds, (unsigned long long)win32_rounds, (unsigned long long)win32_reloads,
            (unsigned long long)g_m0.funcs_def, (unsigned long long)funcs_gt_2mib, (unsigned long long)g_m0.frames_gt_1mib,
            (unsigned long long)g_m0.max_frame_bytes, (unsigned long long)names_ge64,
            (unsigned long long)g_m0.params_total, (unsigned long long)g_m0.params_p_reg, (unsigned long long)g_m0.params_p_mem,
            (unsigned long long)g_m0.params_p_stk, (unsigned long long)g_m0.locals_total, (unsigned long long)g_m0.locals_reg,
            (unsigned long long)g_m0.locals_mem, (unsigned long long)g_m0.locals_vla,
            (unsigned long long)g_m0.fbreg_s1, (unsigned long long)g_m0.fbreg_s2, (unsigned long long)g_m0.fbreg_s3,
            (unsigned long long)g_m0.scopes_total, (unsigned long long)g_m0.scopes_nonempty,
            (unsigned long long)globals_def, (unsigned long long)globals_tls, (unsigned long long)g_m0.goto_labels,
            (unsigned long long)eng->struct_count, (unsigned long long)used_structs,
            (unsigned long long)decl_fields, (unsigned long long)used_fields,
            (unsigned long long)decl_typedefs, (unsigned long long)used_typedefs,
            (unsigned int)types_fit_64k,
            eng->elf_out_size, eh_fdes, (unsigned long long)m5_eh_delta,
            (unsigned long long)type_bytes_ref4, (unsigned long long)type_bytes_ref2,
            (unsigned long long)dbg_total_base, (unsigned long long)dbg_total_compact,
            (unsigned long long)inline_name_bytes, (unsigned long long)unique_name_count, (unsigned long long)unique_name_bytes,
            (unsigned long long)eng->hot_slab.used, (unsigned long long)eng->work_slab.used,
            (unsigned long long)eng->dense_slab.used, (unsigned long long)eng->slab.used,
            (unsigned long long)rss_kb, (unsigned long long)huge_kb, ru.ru_minflt);
        fclose(fp);
    }

    // 9. Optional binary dump of real engine sqlite3.c streams for 9700X kernel microbenchmarks!
    const char* dump_dir = getenv("M0_DUMP_DIR");
    if (dump_dir && dump_dir[0])
    {
        m0_write_bin(dump_dir, "src.bin", eng->src_arena, eng->src_len);
        uint32_t* d_off = (uint32_t*)malloc((size_t)mn * 4u);
        uint32_t* d_len = (uint32_t*)malloc((size_t)mn * 4u);
        uint32_t* d_pos = (uint32_t*)malloc((size_t)mn * 4u);
        uint32_t* d_arg = (uint32_t*)malloc((size_t)mn * 4u);
        for (uint32_t i = 0u; i < mn; i++)
        {
            d_off[i] = g_m0.mops[i].text_off;
            d_len[i] = g_m0.mops[i].len;
            d_pos[i] = (g_m0.mops[i].flags & M0_DBG_LINE_ZERO) ? 0u : g_m0.mops[i].pos;
            // Clamp pos to main file for rows.c single-file benchmark compatibility
            if (d_pos[i] >= eng->src_len) d_pos[i] = 0u;
            d_arg[i] = g_m0.mops[i].is_br ? (g_m0.mops[i].arg | 0x80000000u) : (g_m0.mops[i].is_lbl ? g_m0.mops[i].arg : 0u);
        }
        m0_write_bin(dump_dir, "op_offset.bin", d_off, (size_t)mn * 4u);
        m0_write_bin(dump_dir, "op_length.bin", d_len, (size_t)mn * 4u);
        m0_write_bin(dump_dir, "op_position.bin", d_pos, (size_t)mn * 4u);
        m0_write_bin(dump_dir, "op_arg.bin", d_arg, (size_t)mn * 4u);
        free(d_off); free(d_len); free(d_pos); free(d_arg);

        // Dump row flags (addr, flag pairs) for prologue_end / epilogue_begin
        uint32_t* rfl = (uint32_t*)malloc((size_t)nrows * 8u);
        uint32_t rfl_n = 0u;
        for (uint32_t r = 0u; r < nrows; r++)
        {
            uint32_t f = 0u;
            if (r_fl[r] & M0_DBG_PROLOGUE_END) f |= 0x10000u | (10u << 8);
            if (r_fl[r] & M0_DBG_EPILOGUE_BEG) f |= (11u << 8);
            if (f) { rfl[rfl_n++] = r_off[r]; rfl[rfl_n++] = f; }
        }
        m0_write_bin(dump_dir, "row_flags.bin", rfl, (size_t)rfl_n * 4u);
        free(rfl);

        // Dump events & identifier string table for entries.c
        uint32_t en = g_m0.ev_n;
        uint32_t* ek = (uint32_t*)malloc((size_t)en * 4u);
        uint32_t* nm = (uint32_t*)malloc((size_t)en * 4u);
        uint32_t* hm = (uint32_t*)malloc((size_t)en * 4u);
        uint32_t* st = (uint32_t*)malloc((size_t)en * 4u);
        uint32_t* sr = (uint32_t*)malloc((size_t)en * 4u);
        uint32_t* ed = (uint32_t*)malloc((size_t)en * 4u);
        for (uint32_t i = 0u; i < en; i++)
        {
            ek[i] = g_m0.evs[i].kind;
            nm[i] = g_m0.evs[i].name_id;
            hm[i] = g_m0.evs[i].home;
            st[i] = g_m0.evs[i].start;
            sr[i] = g_m0.evs[i].store;
            ed[i] = g_m0.evs[i].end;
        }
        m0_write_bin(dump_dir, "ev_kind.bin", ek, (size_t)en * 4u);
        m0_write_bin(dump_dir, "ev_name.bin", nm, (size_t)en * 4u);
        m0_write_bin(dump_dir, "ev_line.bin", ev_lines, (size_t)en * 4u);
        m0_write_bin(dump_dir, "ev_home.bin", hm, (size_t)en * 4u);
        m0_write_bin(dump_dir, "ev_start.bin", st, (size_t)en * 4u);
        m0_write_bin(dump_dir, "ev_store.bin", sr, (size_t)en * 4u);
        m0_write_bin(dump_dir, "ev_end.bin", ed, (size_t)en * 4u);
        free(ek); free(nm); free(hm); free(st); free(sr); free(ed);

        // Dump contiguous name text + at + len arrays indexed by ident_id
        uint32_t nid_max = eng->ident_count + 1u;
        uint32_t* nat = (uint32_t*)calloc(nid_max, 4u);
        uint32_t* nln = (uint32_t*)calloc(nid_max, 4u);
        size_t ncap = 65536u, nused = 0u;
        uint8_t* ntxt = (uint8_t*)malloc(ncap);
        for (uint32_t id = 1u; id < nid_max; id++)
        {
            const uint8_t* p = wf_ident_ptr(eng, id);
            uint32_t l = eng->ident_str_len[id];
            if (nused + l + 65u >= ncap)
            {
                ncap = (ncap + l + 65u) * 2u;
                ntxt = (uint8_t*)realloc(ntxt, ncap);
            }
            nat[id] = (uint32_t)nused;
            nln[id] = l;
            if (p && l) memcpy(ntxt + nused, p, l);
            ntxt[nused + l] = 0u;
            nused += l + 1u;
        }
        memset(ntxt + nused, 0, 64u);
        m0_write_bin(dump_dir, "name_text.bin", ntxt, nused + 64u);
        m0_write_bin(dump_dir, "name_at.bin", nat, (size_t)nid_max * 4u);
        m0_write_bin(dump_dir, "name_len.bin", nln, (size_t)nid_max * 4u);
        free(nat); free(nln); free(ntxt);
    }

    // Cleanup
    for (uint32_t i = 0u; i < nfiles; i++) free(files[i].nls);
    free(files); free(r_off); free(r_pos); free(r_file); free(r_line); free(r_col);
    free(r_mop); free(r_fl); free(r_at_lbl); free(r_mark); free(lbl_to_row);
    free(rf_off); free(rf_file); free(rf_line); free(rf_col); free(rf_fl); free(rf_mark);
    free(seen_id); free(ev_lines);
}
