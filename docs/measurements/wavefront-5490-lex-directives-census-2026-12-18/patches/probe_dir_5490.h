#pragma once
// Disposable read-only passive census probe for buster#5490 (WF_STG_LEX directive handling).
// Zero production edits; zero effect on compiler state or emitted .o bytes.

typedef struct WfDir5490Probe
{
    // 1. Entry & loop structure in wf_handle_directive
    uint64_t handle_dir_calls;
    uint64_t handle_dir_iters;
    uint64_t handle_dir_hash_ws;         // whitespace between '#' and directive name
    uint64_t handle_dir_stop_lex_total;
    uint64_t stop_lex_define;
    uint64_t stop_lex_undef;
    uint64_t stop_lex_include;
    uint64_t stop_lex_pragma;
    uint64_t stop_lex_line;
    uint64_t stop_lex_if_counter;
    uint64_t stop_lex_other;

    // 2. Executed directive counts by kind (excluding stop_lex re-entries)
    uint64_t dir_define;
    uint64_t dir_undef;
    uint64_t dir_ifdef;
    uint64_t dir_ifndef;
    uint64_t dir_if;
    uint64_t dir_elif_active;            // #elif hit while active (always skips)
    uint64_t dir_elif_inactive;          // #elif evaluated inside wf_warp_inactive_if / resume
    uint64_t dir_else;
    uint64_t dir_endif;
    uint64_t dir_include;
    uint64_t dir_include_next;
    uint64_t dir_pragma;
    uint64_t dir_line;
    uint64_t dir_empty_hash;
    uint64_t dir_error;
    uint64_t dir_other;

    // 3. Dispatch path breakdown (fast switch vs slow_cold)
    uint64_t disp_fast_endif;
    uint64_t disp_fast_else;
    uint64_t disp_fast_elif;
    uint64_t disp_fast_def_le64;
    uint64_t disp_fast_def_gt64;
    uint64_t disp_fast_ifdef;
    uint64_t disp_fast_ifndef;
    uint64_t disp_fast_if_0;
    uint64_t disp_fast_if_1;
    uint64_t disp_fast_if_expr;
    uint64_t disp_fast_undef;
    uint64_t disp_slow_direct;
    uint64_t disp_slow_from_def;
    uint64_t disp_slow_from_ifdef;

    // 4. Conditional branch outcomes
    uint64_t ifdef_true;
    uint64_t ifdef_false;
    uint64_t ifndef_true;
    uint64_t ifndef_false;
    uint64_t if_true;
    uint64_t if_false;
    uint64_t elif_eval_true;
    uint64_t elif_eval_false;

    // 5. #define sub-kind taxonomy (mutually exclusive sum == dir_define)
    uint64_t def_kind_empty;             // #define FOO (no body / comment-only)
    uint64_t def_kind_1tok_int;          // #define FOO 42 / 0x10 / 201710L / 1U
    uint64_t def_kind_1tok_ident;        // #define FOO BAR
    uint64_t def_kind_1tok_str_chr;      // #define FOO "str" / 'c'
    uint64_t def_kind_1tok_other;        // #define FOO 3.14 / + / ...
    uint64_t def_kind_multi_tok_obj;     // #define FOO (1) / (-1) / (a + b) / ...
    uint64_t def_kind_func_like;         // #define FOO(...) ...

    // 6. #define fast-path vs wf_pp_define_full_cold routing & escape audit
    uint64_t def_fast_empty_eol;         // nlen == nl_off
    uint64_t def_fast_empty_ws_cmt;      // vp_off >= nl_off or comment tail
    uint64_t def_fast_int_le64;          // <=64B plain int -> wf_register_define
    uint64_t def_fast_int_gt64;          // >64B plain int -> wf_register_define
    uint64_t def_full_cold_total;
    uint64_t def_full_from_le64;
    uint64_t def_full_from_gt64;
    uint64_t def_full_from_slow;
    // Mutually exclusive escape reasons inside wf_pp_define_full_cold:
    uint64_t def_esc_func_like;          // src[after_name] == '('
    uint64_t def_esc_empty_cmt;          // resolved to WF_MAC_EMPTY in full_cold
    uint64_t def_esc_paren_neg_L_int;    // HAS_INT set in full_cold, not plain single int (e.g. (1), (-1), 1L)
    uint64_t def_esc_plain_int_missed;   // resolved to WF_MAC_SINGLE WF_TOK_INT in full_cold (missed fast path)
    uint64_t def_esc_u_or_wide_int;      // single numeric token starting with digit (e.g. 1U, 0x1ULL, >31b)
    uint64_t def_esc_single_ident;       // single ident body (#define A B)
    uint64_t def_esc_single_str_chr;     // single string/char body
    uint64_t def_esc_single_other;       // single non-ident/int/str token (float, punct)
    uint64_t def_esc_multi_le64;         // multi-token object-like, raw_len <= 64, no splice
    uint64_t def_esc_multi_gt64_1line;   // multi-token object-like, raw_len > 64, single line
    uint64_t def_esc_multiline_splice;   // contains backslash-newline splice

    // 7. #define interning, registration, & #5271 burst-prefetch audit (musl 5.255 M mystery!)
    uint64_t def_intern_calls;
    uint64_t def_intern_t1s;             // 1..8 B
    uint64_t def_intern_t1s_hit;
    uint64_t def_intern_t1s_cold;
    uint64_t def_intern_t1m;             // 9..24 B
    uint64_t def_intern_t1m_hit;
    uint64_t def_intern_t1m_ins_zc;      // inline insert zero-copy
    uint64_t def_intern_t1m_ins_pool;    // inline insert str_pool copy
    uint64_t def_intern_t1m_cold;        // wf_t1_intern_24_entry_cold fallback
    uint64_t def_intern_l2;              // >24 B
    uint64_t reg_def_calls;
    uint64_t reg_def_new_macro;          // mid == 0
    uint64_t reg_def_redef_macro;        // mid != 0
    uint64_t reg_def_note_mut_cold;
    uint64_t reg_def_hdr_rec_eff_cold;
    uint64_t reg_def_bump_ver_cold;
    uint64_t reg_def_tag_name_cold;
    uint64_t reg_def_persist_true;       // eng->batch_ident_persist != 0
    uint64_t def_full_new_macro;
    uint64_t def_full_redef_macro;
    uint64_t def_full_line_scan_ge8;     // raw_len >= 8 __LINE__ SIMD scan
    uint64_t def_full_line_scan_cand;    // found "__"
    uint64_t def_full_hdr_rec_eff;       // wf_hdr_rec_mac_eff_cold from full_cold
    uint64_t def_full_batch_hash;        // wf_hash_bytes64 in batch/hdr_cache mode
    uint64_t def_pf_trigger_calls;       // wf_prefetch_define_burst_leaf invoked
    uint64_t def_pf_lines_prefetched;    // sum of returned counts
    uint64_t def_pf_bypassed_persist;    // def_streak>=3 skipped due to batch_ident_persist && !hdr_rec_active

    // 8. #if / #elif flat evaluator & wf_pp_eval_if_cold escape audit
    uint64_t if_flat_calls;
    uint64_t if_flat_ok;
    uint64_t if_flat_fail;
    uint64_t if_cold_calls;
    uint64_t if_name_val_calls;
    uint64_t if_name_val_exact_hit;      // wf_try_get_macro_int_exact succeeded
    uint64_t if_name_val_ifx_ok;         // wf_ifx_expand succeeded
    uint64_t if_name_val_ifx_fail;       // fell through false
    // Mutually exclusive rejection reasons when wf_try_eval_if_flat fails:
    uint64_t if_esc_has_builtin;         // __has_include / __has_attribute / __has_builtin / __has_feature
    uint64_t if_esc_bitwise_or_arith;    // &, |, ^, ~, <<, >>, *, /, %, ?, :
    uint64_t if_esc_unary_sign_or_negcmp;// leading +/- or !(a == b)
    uint64_t if_esc_char_lit;            // character literal '...'
    uint64_t if_esc_u_or_wide_int;       // U/u suffix or >31-bit integer
    uint64_t if_esc_func_macro;          // function-like macro call F(...)
    uint64_t if_esc_macro_val_fail;      // object macro expansion failed wf_pp_if_name_value
    uint64_t if_esc_parens_or_depth;     // depth >= 8 or (expr) op
    uint64_t if_esc_splice_or_skip;      // backslash splice or skip_operand refused
    uint64_t if_esc_dep_track;           // dep_track refused short-circuit
    uint64_t if_esc_other;

    // 9. Mixed consecutive directive-line burst lengths & #define streak lengths
    uint64_t mix_burst_total;            // completed calls to wf_handle_directive with >=1 executed dir
    uint64_t mix_burst_h1;               // len == 1
    uint64_t mix_burst_h2;               // len == 2
    uint64_t mix_burst_h3;               // len == 3
    uint64_t mix_burst_h4_7;             // len 4..7
    uint64_t mix_burst_h8_15;            // len 8..15
    uint64_t mix_burst_h16_31;           // len 16..31
    uint64_t mix_burst_h32p;             // len >= 32
    uint64_t mix_burst_dirs_ge2;         // sum of directives in bursts of len >= 2
    uint64_t mix_burst_dirs_ge4;         // sum of directives in bursts of len >= 4
    uint64_t mix_burst_max;
    // Why mixed directive bursts ended:
    uint64_t burst_end_stop_lex;
    uint64_t burst_end_eof;
    uint64_t burst_end_code;
    uint64_t burst_end_line_cmt;         // next non-ws is //
    uint64_t burst_end_block_cmt;        // next non-ws is /*
    uint64_t burst_end_ws_scan_loop;     // entered 64B whitespace scan in wf_handle_directive
    uint64_t burst_cont_immediate_hash;  // src[pos] == '#' directly (0 ws)
    uint64_t burst_cont_1nl_hash;        // src[pos] == '\n' && src[pos+1] == '#'
    uint64_t burst_cont_ws_hash;         // 64B ws scan landed on '#'
    // Pure #define streak lengths:
    uint64_t def_streak_total;
    uint64_t def_streak_h1;
    uint64_t def_streak_h2;
    uint64_t def_streak_h3;
    uint64_t def_streak_h4_7;
    uint64_t def_streak_h8_15;
    uint64_t def_streak_h16_31;
    uint64_t def_streak_h32p;
    uint64_t def_streak_defs_ge4;
    uint64_t def_streak_max;
    // Idiom counts:
    uint64_t idiom_ifndef_define;        // #ifndef X immediately followed by #define X (same name!)
    uint64_t idiom_ifndef_define_endif;  // 3-line #ifndef X / #define X ... / #endif
    uint64_t idiom_hdr_guard_top;        // #ifndef X / #define X at header entry (inc_depth > 0)

    // 10. wf_warp_directive_line & wf_pp_tail_is_ws_or_comment audit
    uint64_t warp_dir_calls;
    uint64_t warp_dir_from_skip_fast;
    uint64_t warp_dir_from_def_gt64;
    uint64_t warp_dir_from_slow_cold;
    uint64_t warp_dir_from_skip_inactive;
    uint64_t warp_dir_fast1_clean_nl;    // fast path 1 hit on 1st chunk
    uint64_t warp_dir_fast2_splice_nl;   // fast path 2 (m_bad==0) hit
    uint64_t warp_dir_slow_ev;           // reached event loop (comments/quotes/cr)
    uint64_t warp_dir_extra_chunks;      // loop iterations beyond the 1st 64B chunk
    uint64_t tail_ws_calls;
    uint64_t tail_ws_from_mask_fb;       // called from wf_tail_mask_ws_or_cmt
    uint64_t tail_ws_from_def_gt64;      // called from #define >64B int check
    uint64_t tail_ws_from_def_full_emp;  // called from wf_pp_define_full_cold empty check
    uint64_t tail_ws_from_def_full_int;  // called from wf_pp_define_full_cold int tail check
    uint64_t tail_ws_ret_true_ws;        // returned true (ws only)
    uint64_t tail_ws_ret_true_lcmt;      // returned true (// comment)
    uint64_t tail_ws_ret_true_bcmt;      // returned true (/* */ comment)
    uint64_t tail_ws_ret_false;          // returned false (non-ws/comment token)

    // 11. #include sub-phase & outcome breakdown
    uint64_t inc_calls;
    uint64_t inc_angled;
    uint64_t inc_quoted;
    uint64_t inc_computed;
    uint64_t inc_is_next;
    uint64_t inc_hit_ang_cache;          // O(1) wf_hdr_ang_find hit
    uint64_t inc_hit_vfs_inline;         // inline VFS HT hit
    uint64_t inc_vfs_inline_probes;      // total loop probes in inline VFS HT
    uint64_t inc_hit_vfs_cold_ht;        // abs/next VFS HT hit
    uint64_t inc_vfs_miss_open_call;     // vhit < 0 -> called wf_pp_open_or_vfs_cold
    uint64_t inc_open_resolved_vfs;      // open_or_vfs_cold returned vhit >= 0 (no disk read)
    uint64_t inc_open_disk_fd;           // open_or_vfs_cold returned fd >= 0
    uint64_t inc_act_hdr_ino_cached;     // wf_hdr_ino_find >= 0 -> push_cached_hdr
    uint64_t inc_act_vfs_guard_skip;     // skipped via VFS guard_checked + wf_is_macro_defined_src
    uint64_t inc_act_cond_hdr_replay;    // wf_cond_hdr_try_cold hit
    uint64_t inc_act_hdr_var_replay;     // wf_hdr_try_match_cold hit
    uint64_t inc_act_vfs_push_enter;     // entered header from VFS arena
    uint64_t inc_act_fd_push_enter;      // entered via wf_pp_push_fd_cold
    uint64_t inc_push_cached_calls;      // total wf_pp_push_cached_hdr_cold calls
    uint64_t inc_push_cached_guard_skip; // skipped inside push_cached_hdr_cold (pragma_once or guard)
    uint64_t inc_push_cached_entered;    // actually pushed inside push_cached_hdr_cold
    uint64_t inc_guard_note_calls;       // wf_hdr_guard_note_cold calls
    uint64_t inc_detect_guard_calls;     // wf_pp_detect_guard_cold calls
    uint64_t inc_pop_calls;              // wf_pp_pop_include_cold calls

    // 12. wf_is_macro_defined_src caller & outcome breakdown
    uint64_t isdef_calls;
    uint64_t isdef_true;
    uint64_t isdef_false;
    uint64_t isdef_pre_note_calls;       // wf_pre_note_tested_cold
    uint64_t isdef_hdr_rec_dep_calls;    // wf_hdr_rec_dep_cold
} WfDir5490Probe;

static WfDir5490Probe g_d5490;

static bool d5490_get_env(const char* key, char* out, size_t out_cap)
{
    bool found = false;
    static char env_buf[65536];
    static size_t env_len = 0u;
    static bool env_loaded = false;
    if (!env_loaded)
    {
        env_loaded = true;
        int fd = open("/proc/self/environ", O_RDONLY);
        if (fd >= 0)
        {
            ssize_t n = read(fd, env_buf, sizeof(env_buf) - 1u);
            if (n > 0)
            {
                env_len = (size_t)n;
                env_buf[env_len] = '\0';
            }
            (void)close(fd);
        }
    }
    const size_t klen = strlen(key);
    size_t p = 0u;
    while (p < env_len)
    {
        const char* const entry = env_buf + p;
        const size_t elen = strlen(entry);
        if (elen > klen && memcmp(entry, key, klen) == 0 && entry[klen] == '=')
        {
            const size_t vlen = elen - klen - 1u;
            const size_t cp = vlen < out_cap - 1u ? vlen : out_cap - 1u;
            memcpy(out, entry + klen + 1u, cp);
            out[cp] = '\0';
            found = true;
            break;
        }
        p += elen + 1u;
    }
    return found;
}

static inline void d5490_record_mix_burst(uint32_t cnt)
{
    if (cnt == 0u)
    {
        return;
    }
    g_d5490.mix_burst_total += 1u;
    if (cnt == 1u) g_d5490.mix_burst_h1 += 1u;
    else if (cnt == 2u) g_d5490.mix_burst_h2 += 1u;
    else if (cnt == 3u) g_d5490.mix_burst_h3 += 1u;
    else if (cnt <= 7u) g_d5490.mix_burst_h4_7 += 1u;
    else if (cnt <= 15u) g_d5490.mix_burst_h8_15 += 1u;
    else if (cnt <= 31u) g_d5490.mix_burst_h16_31 += 1u;
    else g_d5490.mix_burst_h32p += 1u;
    if (cnt >= 2u) g_d5490.mix_burst_dirs_ge2 += cnt;
    if (cnt >= 4u) g_d5490.mix_burst_dirs_ge4 += cnt;
    if (cnt > g_d5490.mix_burst_max) g_d5490.mix_burst_max = cnt;
}

static inline void d5490_record_def_streak(uint32_t cnt)
{
    if (cnt == 0u)
    {
        return;
    }
    g_d5490.def_streak_total += 1u;
    if (cnt == 1u) g_d5490.def_streak_h1 += 1u;
    else if (cnt == 2u) g_d5490.def_streak_h2 += 1u;
    else if (cnt == 3u) g_d5490.def_streak_h3 += 1u;
    else if (cnt <= 7u) g_d5490.def_streak_h4_7 += 1u;
    else if (cnt <= 15u) g_d5490.def_streak_h8_15 += 1u;
    else if (cnt <= 31u) g_d5490.def_streak_h16_31 += 1u;
    else g_d5490.def_streak_h32p += 1u;
    if (cnt >= 4u) g_d5490.def_streak_defs_ge4 += cnt;
    if (cnt > g_d5490.def_streak_max) g_d5490.def_streak_max = cnt;
}

static inline bool d5490_is_ident(uint8_t c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

static bool d5490_tail_ws_cmt(const uint8_t* src, uint64_t p, uint64_t line_end)
{
    while (p < line_end)
    {
        const uint8_t c = src[p];
        if (c == ' ' || c == '\t' || c == '\r') { p += 1u; continue; }
        if (c == '/' && p + 1u < line_end)
        {
            if (src[p + 1u] == '/') return true;
            if (src[p + 1u] == '*')
            {
                p += 2u;
                while (p + 1u < line_end && !(src[p] == '*' && src[p + 1u] == '/')) p += 1u;
                if (p + 1u >= line_end) return false;
                p += 2u;
                continue;
            }
        }
        return false;
    }
    return true;
}

// Read-only classification of a #define body entering wf_pp_define_full_cold.
static void d5490_classify_def_full(
    const uint8_t* src, uint64_t after_name, uint64_t line_end,
    uint8_t final_mac_kind, uint8_t final_single_kind, uint32_t final_flags)
{
    const uint64_t raw_len = line_end > after_name ? (line_end - after_name) : 0u;
    if (raw_len > 0u && src[after_name] == '(')
    {
        g_d5490.def_kind_func_like += 1u;
        g_d5490.def_esc_func_like += 1u;
        return;
    }
    if (final_mac_kind == WF_MAC_EMPTY)
    {
        g_d5490.def_kind_empty += 1u;
        g_d5490.def_esc_empty_cmt += 1u;
        return;
    }
    if (final_mac_kind == WF_MAC_SINGLE && final_single_kind == WF_TOK_INT)
    {
        g_d5490.def_kind_1tok_int += 1u;
        g_d5490.def_esc_plain_int_missed += 1u;
        return;
    }
    // Check for backslash-newline splice anywhere in [after_name, line_end)
    bool has_splice = false;
    for (uint64_t k = after_name; k + 1u < line_end; k += 1u)
    {
        if (src[k] == '\\' && (src[k + 1u] == '\n' || (src[k + 1u] == '\r' && k + 2u < line_end && src[k + 2u] == '\n')))
        {
            has_splice = true;
            break;
        }
    }
    // Trim leading ws and trailing newline
    uint64_t p = after_name;
    uint64_t e = line_end;
    if (e > p && src[e - 1u] == '\n') e -= 1u;
    while (p < e && (src[p] == ' ' || src[p] == '\t' || src[p] == '\r')) p += 1u;
    // Also skip leading block comment if any
    while (p + 1u < e && src[p] == '/' && src[p + 1u] == '*')
    {
        p += 2u;
        while (p + 1u < e && !(src[p] == '*' && src[p + 1u] == '/')) p += 1u;
        p = (p + 1u < e) ? (p + 2u) : e;
        while (p < e && (src[p] == ' ' || src[p] == '\t' || src[p] == '\r')) p += 1u;
    }
    // Check if single token
    bool is_1tok = false;
    uint32_t tok_cls = 0u; // 1=ident, 2=int/num, 3=str/chr, 4=other
    if (p < e)
    {
        uint64_t q = p;
        const uint8_t c0 = src[q];
        if ((c0 >= 'a' && c0 <= 'z') || (c0 >= 'A' && c0 <= 'Z') || c0 == '_')
        {
            while (q < e && d5490_is_ident(src[q])) q += 1u;
            if (d5490_tail_ws_cmt(src, q, e))
            {
                is_1tok = true;
                tok_cls = 1u;
            }
        }
        else if (c0 >= '0' && c0 <= '9')
        {
            bool is_float = false;
            while (q < e && (d5490_is_ident(src[q]) || src[q] == '.'))
            {
                if (src[q] == '.') is_float = true;
                q += 1u;
            }
            if (d5490_tail_ws_cmt(src, q, e))
            {
                is_1tok = true;
                tok_cls = is_float ? 4u : 2u;
            }
        }
        else if (c0 == '"' || c0 == '\'')
        {
            q += 1u;
            while (q < e && src[q] != c0)
            {
                if (src[q] == '\\' && q + 1u < e) q += 2u;
                else q += 1u;
            }
            if (q < e && src[q] == c0)
            {
                q += 1u;
                if (d5490_tail_ws_cmt(src, q, e))
                {
                    is_1tok = true;
                    tok_cls = 3u;
                }
            }
        }
        else
        {
            q += 1u;
            if (d5490_tail_ws_cmt(src, q, e))
            {
                is_1tok = true;
                tok_cls = 4u;
            }
        }
    }

    // Taxonomy bucket (def_kind_*)
    if (is_1tok)
    {
        if (tok_cls == 1u) g_d5490.def_kind_1tok_ident += 1u;
        else if (tok_cls == 2u) g_d5490.def_kind_1tok_int += 1u;
        else if (tok_cls == 3u) g_d5490.def_kind_1tok_str_chr += 1u;
        else g_d5490.def_kind_1tok_other += 1u;
    }
    else
    {
        g_d5490.def_kind_multi_tok_obj += 1u;
    }

    // Escape reason bucket (def_esc_*)
    if ((final_flags & BUSTER_WF_MAC_HAS_INT) != 0u)
    {
        g_d5490.def_esc_paren_neg_L_int += 1u;
    }
    else if (is_1tok && tok_cls == 2u)
    {
        g_d5490.def_esc_u_or_wide_int += 1u;
    }
    else if (is_1tok && tok_cls == 1u)
    {
        g_d5490.def_esc_single_ident += 1u;
    }
    else if (is_1tok && tok_cls == 3u)
    {
        g_d5490.def_esc_single_str_chr += 1u;
    }
    else if (is_1tok && tok_cls == 4u)
    {
        g_d5490.def_esc_single_other += 1u;
    }
    else if (has_splice)
    {
        g_d5490.def_esc_multiline_splice += 1u;
    }
    else if (raw_len <= 64u)
    {
        g_d5490.def_esc_multi_le64 += 1u;
    }
    else
    {
        g_d5490.def_esc_multi_gt64_1line += 1u;
    }
}

// Read-only classification of why wf_try_eval_if_flat returned false.
static void d5490_classify_if_escape(const uint8_t* s, uint32_t n, bool dep_track, bool name_val_failed)
{
    bool has_builtin = false;
    bool has_bit_arith = false;
    bool has_char_lit = false;
    bool has_u_num = false;
    bool has_func_call = false;
    bool has_splice = false;
    bool has_unary_sign = false;
    uint32_t max_depth = 0u;
    uint32_t cur_depth = 0u;
    for (uint32_t i = 0u; i < n; )
    {
        const uint8_t c = s[i];
        if (c == '/' && i + 1u < n && s[i + 1u] == '/') break;
        if (c == '/' && i + 1u < n && s[i + 1u] == '*')
        {
            i += 2u;
            while (i + 1u < n && !(s[i] == '*' && s[i + 1u] == '/')) i += 1u;
            i = (i + 1u < n) ? (i + 2u) : n;
            continue;
        }
        if (c == '\\') { has_splice = true; i += 1u; continue; }
        if (c == '\'') { has_char_lit = true; i += 1u; continue; }
        if (c == '(')
        {
            cur_depth += 1u;
            if (cur_depth > max_depth) max_depth = cur_depth;
            i += 1u;
            continue;
        }
        if (c == ')')
        {
            if (cur_depth > 0u) cur_depth -= 1u;
            i += 1u;
            continue;
        }
        if (c == '^' || c == '~' || c == '*' || c == '/' || c == '%' || c == '?' || c == ':' || c == ',')
        {
            has_bit_arith = true;
            i += 1u;
            continue;
        }
        if (c == '&' && !(i + 1u < n && s[i + 1u] == '&')) { has_bit_arith = true; i += 1u; continue; }
        if (c == '|' && !(i + 1u < n && s[i + 1u] == '|')) { has_bit_arith = true; i += 1u; continue; }
        if ((c == '<' && i + 1u < n && s[i + 1u] == '<') || (c == '>' && i + 1u < n && s[i + 1u] == '>'))
        {
            has_bit_arith = true;
            i += 2u;
            continue;
        }
        if (c == '-' || c == '+') { has_unary_sign = true; i += 1u; continue; }
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_')
        {
            const uint32_t st = i;
            while (i < n && d5490_is_ident(s[i])) i += 1u;
            const uint32_t ilen = i - st;
            if (ilen >= 6u && memcmp(s + st, "__has_", 6u) == 0)
            {
                has_builtin = true;
            }
            else if (!(ilen == 7u && memcmp(s + st, "defined", 7u) == 0))
            {
                uint32_t k = i;
                while (k < n && (s[k] == ' ' || s[k] == '\t')) k += 1u;
                if (k < n && s[k] == '(') has_func_call = true;
            }
            continue;
        }
        if (c >= '0' && c <= '9')
        {
            const uint32_t st = i;
            while (i < n && d5490_is_ident(s[i])) i += 1u;
            const uint32_t nlen = i - st;
            if (nlen >= 10u) has_u_num = true;
            for (uint32_t k = st; k < i; k += 1u)
            {
                if (s[k] == 'U' || s[k] == 'u') has_u_num = true;
            }
            continue;
        }
        i += 1u;
    }

    if (has_builtin) g_d5490.if_esc_has_builtin += 1u;
    else if (has_char_lit) g_d5490.if_esc_char_lit += 1u;
    else if (has_bit_arith) g_d5490.if_esc_bitwise_or_arith += 1u;
    else if (has_func_call) g_d5490.if_esc_func_macro += 1u;
    else if (has_u_num) g_d5490.if_esc_u_or_wide_int += 1u;
    else if (name_val_failed) g_d5490.if_esc_macro_val_fail += 1u;
    else if (has_splice) g_d5490.if_esc_splice_or_skip += 1u;
    else if (max_depth >= 8u) g_d5490.if_esc_parens_or_depth += 1u;
    else if (has_unary_sign) g_d5490.if_esc_unary_sign_or_negcmp += 1u;
    else if (dep_track) g_d5490.if_esc_dep_track += 1u;
    else g_d5490.if_esc_other += 1u;
}

static void d5490_append_u64(char* buf, size_t cap, size_t* io_p, uint64_t v)
{
    char tmp[32];
    size_t n = 0u;
    if (v == 0u) tmp[n++] = '0';
    else
    {
        while (v > 0u)
        {
            tmp[n++] = (char)('0' + (v % 10u));
            v /= 10u;
        }
    }
    while (n > 0u && *io_p + 1u < cap) buf[(*io_p)++] = tmp[--n];
}

static void d5490_append_kv(char* buf, size_t cap, size_t* io_p, const char* k, uint64_t v)
{
    const size_t kl = strlen(k);
    if (*io_p + kl + 32u >= cap) return;
    memcpy(buf + *io_p, k, kl);
    *io_p += kl;
    buf[(*io_p)++] = '\t';
    d5490_append_u64(buf, cap, io_p, v);
    buf[(*io_p)++] = '\n';
}

static void d5490_dump_report(void)
{
    char path[512];
    if (!d5490_get_env("D5490_PROBE_OUT", path, sizeof(path)) || path[0] == '\0')
    {
        return;
    }
    static char out[65536];
    size_t p = 0u;
    const char* hdr = "metric\tvalue\n";
    memcpy(out, hdr, strlen(hdr));
    p = strlen(hdr);

#define D5490_E(name) d5490_append_kv(out, sizeof(out), &p, #name, g_d5490.name)
    D5490_E(handle_dir_calls);
    D5490_E(handle_dir_iters);
    D5490_E(handle_dir_hash_ws);
    D5490_E(handle_dir_stop_lex_total);
    D5490_E(stop_lex_define);
    D5490_E(stop_lex_undef);
    D5490_E(stop_lex_include);
    D5490_E(stop_lex_pragma);
    D5490_E(stop_lex_line);
    D5490_E(stop_lex_if_counter);
    D5490_E(stop_lex_other);
    D5490_E(dir_define);
    D5490_E(dir_undef);
    D5490_E(dir_ifdef);
    D5490_E(dir_ifndef);
    D5490_E(dir_if);
    D5490_E(dir_elif_active);
    D5490_E(dir_elif_inactive);
    D5490_E(dir_else);
    D5490_E(dir_endif);
    D5490_E(dir_include);
    D5490_E(dir_include_next);
    D5490_E(dir_pragma);
    D5490_E(dir_line);
    D5490_E(dir_empty_hash);
    D5490_E(dir_error);
    D5490_E(dir_other);
    D5490_E(disp_fast_endif);
    D5490_E(disp_fast_else);
    D5490_E(disp_fast_elif);
    D5490_E(disp_fast_def_le64);
    D5490_E(disp_fast_def_gt64);
    D5490_E(disp_fast_ifdef);
    D5490_E(disp_fast_ifndef);
    D5490_E(disp_fast_if_0);
    D5490_E(disp_fast_if_1);
    D5490_E(disp_fast_if_expr);
    D5490_E(disp_fast_undef);
    D5490_E(disp_slow_direct);
    D5490_E(disp_slow_from_def);
    D5490_E(disp_slow_from_ifdef);
    D5490_E(ifdef_true);
    D5490_E(ifdef_false);
    D5490_E(ifndef_true);
    D5490_E(ifndef_false);
    D5490_E(if_true);
    D5490_E(if_false);
    D5490_E(elif_eval_true);
    D5490_E(elif_eval_false);
    D5490_E(def_kind_empty);
    D5490_E(def_kind_1tok_int);
    D5490_E(def_kind_1tok_ident);
    D5490_E(def_kind_1tok_str_chr);
    D5490_E(def_kind_1tok_other);
    D5490_E(def_kind_multi_tok_obj);
    D5490_E(def_kind_func_like);
    D5490_E(def_fast_empty_eol);
    D5490_E(def_fast_empty_ws_cmt);
    D5490_E(def_fast_int_le64);
    D5490_E(def_fast_int_gt64);
    D5490_E(def_full_cold_total);
    D5490_E(def_full_from_le64);
    D5490_E(def_full_from_gt64);
    D5490_E(def_full_from_slow);
    D5490_E(def_esc_func_like);
    D5490_E(def_esc_empty_cmt);
    D5490_E(def_esc_paren_neg_L_int);
    D5490_E(def_esc_plain_int_missed);
    D5490_E(def_esc_u_or_wide_int);
    D5490_E(def_esc_single_ident);
    D5490_E(def_esc_single_str_chr);
    D5490_E(def_esc_single_other);
    D5490_E(def_esc_multi_le64);
    D5490_E(def_esc_multi_gt64_1line);
    D5490_E(def_esc_multiline_splice);
    D5490_E(def_intern_calls);
    D5490_E(def_intern_t1s);
    D5490_E(def_intern_t1s_hit);
    D5490_E(def_intern_t1s_cold);
    D5490_E(def_intern_t1m);
    D5490_E(def_intern_t1m_hit);
    D5490_E(def_intern_t1m_ins_zc);
    D5490_E(def_intern_t1m_ins_pool);
    D5490_E(def_intern_t1m_cold);
    D5490_E(def_intern_l2);
    D5490_E(reg_def_calls);
    D5490_E(reg_def_new_macro);
    D5490_E(reg_def_redef_macro);
    D5490_E(reg_def_note_mut_cold);
    D5490_E(reg_def_hdr_rec_eff_cold);
    D5490_E(reg_def_bump_ver_cold);
    D5490_E(reg_def_tag_name_cold);
    D5490_E(reg_def_persist_true);
    D5490_E(def_full_new_macro);
    D5490_E(def_full_redef_macro);
    D5490_E(def_full_line_scan_ge8);
    D5490_E(def_full_line_scan_cand);
    D5490_E(def_full_hdr_rec_eff);
    D5490_E(def_full_batch_hash);
    D5490_E(def_pf_trigger_calls);
    D5490_E(def_pf_lines_prefetched);
    D5490_E(def_pf_bypassed_persist);
    D5490_E(if_flat_calls);
    D5490_E(if_flat_ok);
    D5490_E(if_flat_fail);
    D5490_E(if_cold_calls);
    D5490_E(if_name_val_calls);
    D5490_E(if_name_val_exact_hit);
    D5490_E(if_name_val_ifx_ok);
    D5490_E(if_name_val_ifx_fail);
    D5490_E(if_esc_has_builtin);
    D5490_E(if_esc_bitwise_or_arith);
    D5490_E(if_esc_unary_sign_or_negcmp);
    D5490_E(if_esc_char_lit);
    D5490_E(if_esc_u_or_wide_int);
    D5490_E(if_esc_func_macro);
    D5490_E(if_esc_macro_val_fail);
    D5490_E(if_esc_parens_or_depth);
    D5490_E(if_esc_splice_or_skip);
    D5490_E(if_esc_dep_track);
    D5490_E(if_esc_other);
    D5490_E(mix_burst_total);
    D5490_E(mix_burst_h1);
    D5490_E(mix_burst_h2);
    D5490_E(mix_burst_h3);
    D5490_E(mix_burst_h4_7);
    D5490_E(mix_burst_h8_15);
    D5490_E(mix_burst_h16_31);
    D5490_E(mix_burst_h32p);
    D5490_E(mix_burst_dirs_ge2);
    D5490_E(mix_burst_dirs_ge4);
    D5490_E(mix_burst_max);
    D5490_E(burst_end_stop_lex);
    D5490_E(burst_end_eof);
    D5490_E(burst_end_code);
    D5490_E(burst_end_line_cmt);
    D5490_E(burst_end_block_cmt);
    D5490_E(burst_end_ws_scan_loop);
    D5490_E(burst_cont_immediate_hash);
    D5490_E(burst_cont_1nl_hash);
    D5490_E(burst_cont_ws_hash);
    D5490_E(def_streak_total);
    D5490_E(def_streak_h1);
    D5490_E(def_streak_h2);
    D5490_E(def_streak_h3);
    D5490_E(def_streak_h4_7);
    D5490_E(def_streak_h8_15);
    D5490_E(def_streak_h16_31);
    D5490_E(def_streak_h32p);
    D5490_E(def_streak_defs_ge4);
    D5490_E(def_streak_max);
    D5490_E(idiom_ifndef_define);
    D5490_E(idiom_ifndef_define_endif);
    D5490_E(idiom_hdr_guard_top);
    D5490_E(warp_dir_calls);
    D5490_E(warp_dir_from_skip_fast);
    D5490_E(warp_dir_from_def_gt64);
    D5490_E(warp_dir_from_slow_cold);
    D5490_E(warp_dir_from_skip_inactive);
    D5490_E(warp_dir_fast1_clean_nl);
    D5490_E(warp_dir_fast2_splice_nl);
    D5490_E(warp_dir_slow_ev);
    D5490_E(warp_dir_extra_chunks);
    D5490_E(tail_ws_calls);
    D5490_E(tail_ws_from_mask_fb);
    D5490_E(tail_ws_from_def_gt64);
    D5490_E(tail_ws_from_def_full_emp);
    D5490_E(tail_ws_from_def_full_int);
    D5490_E(tail_ws_ret_true_ws);
    D5490_E(tail_ws_ret_true_lcmt);
    D5490_E(tail_ws_ret_true_bcmt);
    D5490_E(tail_ws_ret_false);
    D5490_E(inc_calls);
    D5490_E(inc_angled);
    D5490_E(inc_quoted);
    D5490_E(inc_computed);
    D5490_E(inc_is_next);
    D5490_E(inc_hit_ang_cache);
    D5490_E(inc_hit_vfs_inline);
    D5490_E(inc_vfs_inline_probes);
    D5490_E(inc_hit_vfs_cold_ht);
    D5490_E(inc_vfs_miss_open_call);
    D5490_E(inc_open_resolved_vfs);
    D5490_E(inc_open_disk_fd);
    D5490_E(inc_act_hdr_ino_cached);
    D5490_E(inc_act_vfs_guard_skip);
    D5490_E(inc_act_cond_hdr_replay);
    D5490_E(inc_act_hdr_var_replay);
    D5490_E(inc_act_vfs_push_enter);
    D5490_E(inc_act_fd_push_enter);
    D5490_E(inc_push_cached_calls);
    D5490_E(inc_push_cached_guard_skip);
    D5490_E(inc_push_cached_entered);
    D5490_E(inc_guard_note_calls);
    D5490_E(inc_detect_guard_calls);
    D5490_E(inc_pop_calls);
    D5490_E(isdef_calls);
    D5490_E(isdef_true);
    D5490_E(isdef_false);
    D5490_E(isdef_pre_note_calls);
    D5490_E(isdef_hdr_rec_dep_calls);
#undef D5490_E

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd >= 0)
    {
        (void)write(fd, out, p);
        (void)close(fd);
    }
}
