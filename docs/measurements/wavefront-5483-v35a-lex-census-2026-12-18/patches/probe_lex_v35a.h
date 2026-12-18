#pragma once
// Disposable read-only passive census probe for buster#5483 V3.5-A.
// Zero production edits; zero effect on compiler state or emitted .o bytes.

enum
{
    V35A_BC_ACTIVE = 0,
    V35A_BC_BCMT = 1,
    V35A_BC_LCMT = 2,
    V35A_BC_WS = 3,
    V35A_BC_SKIP = 4,
    V35A_BC_STR = 5,
    V35A_BC_DIR = 6,
    V35A_BC_COUNT = 7,
};

typedef struct WfV35aProbe
{
    uint64_t bytes[V35A_BC_COUNT];
    uint64_t expected_lexed_bytes;
    uint64_t files_entered;

    // Sub-breakdowns of byte classes
    uint64_t bcmt_inblock_bytes;
    uint64_t bcmt_warp_bytes;
    uint64_t lcmt_inblock_bytes;
    uint64_t lcmt_warp_bytes;
    uint64_t str_inline_bytes;
    uint64_t str_rare_bytes;
    uint64_t char_inline_bytes;
    uint64_t char_rare_bytes;
    uint64_t raw_hex_src_bytes;
    uint64_t raw_dec_src_bytes;
    uint64_t splice_bytes;
    uint64_t dir_inter_ws_bytes;

    // Inner 64B loop iteration outcomes in wf_lex_tile_core
    uint64_t iter_total;
    uint64_t iter_full64_clean;
    uint64_t iter_full64_all_word;
    uint64_t iter_full64_inblock_cmt_only;
    uint64_t inblock_bc_absorbed;
    uint64_t inblock_lc_absorbed;

    // Inner-loop restart reasons (stride != 64 inside wf_lex_tile_core)
    uint64_t restart_bc_warp_pre_empty;
    uint64_t restart_bc_warp_after_emit;
    uint64_t restart_dir_pre_empty;
    uint64_t restart_dir_after_emit;
    uint64_t restart_str_inline_post4;
    uint64_t restart_str_rare_post1;
    uint64_t restart_char_inline_post5;
    uint64_t restart_char_rare_post1;
    uint64_t restart_line_cmt_rare_post1;
    uint64_t restart_div_slash_rare_post1;
    uint64_t restart_bslash_splice_post1;
    uint64_t restart_stray_rare_post1;
    uint64_t restart_op_boundary_rewind;
    uint64_t restart_dir_stop_from_bc;

    // Chained follow-ups inside wf_bc_warp
    uint64_t bc_warp_chained_bc;
    uint64_t bc_warp_chained_lc;
    uint64_t bc_warp_chained_dir;

    // Outer wf_lex_tile_core function call exits (returns to wf_lex_tile)
    uint64_t lex_tile_calls;
    uint64_t core_calls_total;
    uint64_t core_exit_dir_stop;
    uint64_t core_exit_eof;
    uint64_t core_exit_tile_full;
    uint64_t core_exit_step4096;
    uint64_t core_exit_short32;
    uint64_t core_exit_other;
    uint64_t tile_end_cold_calls;
    uint64_t tile_end_prefix_rewinds;

    // Raw-bytes probe & #5236 short_step stats
    uint64_t short_step_triggers;
    uint64_t raw_probe_calls;
    uint64_t raw_probe_hits_hex;
    uint64_t raw_probe_hits_dec;
    uint64_t raw_probe_false_pos;

    // #5221 / #5242 emit chunk stats
    uint64_t emit_chunks_total;
    uint64_t emit_tokens_total;
    uint64_t emit_ntok_0;
    uint64_t emit_ntok_1_16;
    uint64_t emit_ntok_17_32;
    uint64_t emit_ntok_33_48;
    uint64_t emit_ntok_49_64;
    uint64_t emit_multi_char_ops;
    uint64_t emit_adj_op_slow_path;
    uint64_t emit_hi_mask_nonzero;

    // #5264 wf_warp_inactive_if internal counters
    uint64_t skip_if_calls;
    uint64_t skip_if_blocks64;
    uint64_t skip_if_fast_blocks64;
    uint64_t skip_if_event_blocks64;
    uint64_t skip_if_bc_warp_blocks128;
    uint64_t skip_if_hashes;
    uint64_t skip_if_line_stops;
    uint64_t skip_if_quotes_in_line_stops;

    // Rewind byte counters
    uint64_t rewind_core_exit_bytes;
    uint64_t rewind_op_boundary_bytes;
    uint64_t rewind_prefix_bytes;
    uint64_t rewind_splice_bytes;

    // Rewind-exact ring buffer
    uint8_t tag_ring[65536];

    // Optional raw source dump fd (for Part 3 expanded raddbg_main.c)
    int dump_fd;
    int dump_init;
} WfV35aProbe;

static WfV35aProbe g_v35a;

static bool v35a_get_env(const char* key, char* out, size_t out_cap)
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

static void v35a_note_file_span(const uint8_t* src, uint64_t start, uint64_t end)
{
    if (end > start)
    {
        g_v35a.expected_lexed_bytes += (end - start);
        g_v35a.files_entered += 1u;
        if (!g_v35a.dump_init)
        {
            g_v35a.dump_init = 1;
            g_v35a.dump_fd = -1;
            char dpath[512];
            if (v35a_get_env("V35A_DUMP_SRC", dpath, sizeof(dpath)) && dpath[0] != '\0')
            {
                g_v35a.dump_fd = open(dpath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            }
        }
        if (g_v35a.dump_fd >= 0)
        {
            const uint8_t* p = src + start;
            size_t rem = (size_t)(end - start);
            while (rem > 0u)
            {
                ssize_t w = write(g_v35a.dump_fd, p, rem);
                if (w <= 0)
                {
                    break;
                }
                p += (size_t)w;
                rem -= (size_t)w;
            }
            if (src[end - 1u] != '\n')
            {
                const uint8_t nl = '\n';
                (void)write(g_v35a.dump_fd, &nl, 1u);
            }
        }
    }
}

static inline void v35a_mark_range(uint64_t a, uint64_t b, uint8_t cls)
{
    if (b > a)
    {
        for (uint64_t p = a; p < b; p += 1u)
        {
            g_v35a.tag_ring[p & 65535u] = cls;
        }
        g_v35a.bytes[cls] += (b - a);
    }
}

static inline void v35a_mark_masks(uint64_t base, uint32_t n, uint64_t bc_m, uint64_t lc_m, uint64_t ws_orig)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint64_t bit = UINT64_C(1) << i;
        uint8_t cls;
        if ((bc_m & bit) != 0u)
        {
            cls = V35A_BC_BCMT;
            g_v35a.bcmt_inblock_bytes += 1u;
        }
        else if ((lc_m & bit) != 0u)
        {
            cls = V35A_BC_LCMT;
            g_v35a.lcmt_inblock_bytes += 1u;
        }
        else if ((ws_orig & bit) != 0u)
        {
            cls = V35A_BC_WS;
        }
        else
        {
            cls = V35A_BC_ACTIVE;
        }
        g_v35a.tag_ring[(base + i) & 65535u] = cls;
        g_v35a.bytes[cls] += 1u;
    }
}

static inline void v35a_mark_line_cmt(const uint8_t* src, uint64_t a, uint64_t b)
{
    for (uint64_t p = a; p < b; p += 1u)
    {
        const uint8_t c = src[p];
        const uint8_t cls = (c == '\n' || c == '\r') ? V35A_BC_WS : V35A_BC_LCMT;
        g_v35a.tag_ring[p & 65535u] = cls;
        g_v35a.bytes[cls] += 1u;
        if (cls == V35A_BC_LCMT)
        {
            g_v35a.lcmt_warp_bytes += 1u;
        }
    }
}

static inline void v35a_mark_raw_bytes(const uint8_t* src, uint64_t a, uint64_t b, bool is_hex)
{
    if (b > a)
    {
        if (is_hex)
        {
            g_v35a.raw_hex_src_bytes += (b - a);
        }
        else
        {
            g_v35a.raw_dec_src_bytes += (b - a);
        }
        for (uint64_t p = a; p < b; p += 1u)
        {
            const uint8_t c = src[p];
            const uint8_t cls = (c == ' ' || c == '\t' || c == '\n' || c == '\r') ? V35A_BC_WS : V35A_BC_ACTIVE;
            g_v35a.tag_ring[p & 65535u] = cls;
            g_v35a.bytes[cls] += 1u;
        }
    }
}

static inline void v35a_rewind(uint64_t new_pos, uint64_t old_pos, uint64_t* counter_bytes)
{
    if (old_pos > new_pos && (old_pos - new_pos) < 65536u)
    {
        for (uint64_t p = new_pos; p < old_pos; p += 1u)
        {
            const uint8_t cls = g_v35a.tag_ring[p & 65535u];
            g_v35a.bytes[cls] -= 1u;
        }
        *counter_bytes += (old_pos - new_pos);
    }
}

static void v35a_append_kv(char* buf, size_t cap, size_t* pos, const char* key, uint64_t val)
{
    char tmp[128];
    size_t klen = strlen(key);
    size_t n = 0u;
    memcpy(tmp, key, klen);
    n = klen;
    tmp[n++] = '\t';
    char digs[32];
    size_t dn = 0u;
    uint64_t v = val;
    if (v == 0u)
    {
        digs[dn++] = '0';
    }
    else
    {
        while (v > 0u)
        {
            digs[dn++] = (char)('0' + (v % 10u));
            v /= 10u;
        }
    }
    while (dn > 0u)
    {
        tmp[n++] = digs[--dn];
    }
    tmp[n++] = '\n';
    if (*pos + n < cap)
    {
        memcpy(buf + *pos, tmp, n);
        *pos += n;
    }
}

static void v35a_dump_report(void)
{
    if (g_v35a.dump_fd >= 0)
    {
        (void)close(g_v35a.dump_fd);
        g_v35a.dump_fd = -1;
    }
    char path[512];
    if (!v35a_get_env("V35A_PROBE_OUT", path, sizeof(path)) || path[0] == '\0')
    {
        return;
    }
    static char out[16384];
    size_t p = 0u;
    const uint64_t sum7 = g_v35a.bytes[0] + g_v35a.bytes[1] + g_v35a.bytes[2] +
                          g_v35a.bytes[3] + g_v35a.bytes[4] + g_v35a.bytes[5] + g_v35a.bytes[6];
    const uint64_t inner_restarts =
        g_v35a.restart_bc_warp_pre_empty + g_v35a.restart_bc_warp_after_emit +
        g_v35a.restart_dir_pre_empty + g_v35a.restart_dir_after_emit +
        g_v35a.restart_str_inline_post4 + g_v35a.restart_str_rare_post1 +
        g_v35a.restart_char_inline_post5 + g_v35a.restart_char_rare_post1 +
        g_v35a.restart_line_cmt_rare_post1 + g_v35a.restart_div_slash_rare_post1 +
        g_v35a.restart_bslash_splice_post1 + g_v35a.restart_stray_rare_post1 +
        g_v35a.restart_op_boundary_rewind;

#define V35A_E(name, val) v35a_append_kv(out, sizeof(out), &p, name, (val))
    V35A_E("expected_lexed_bytes", g_v35a.expected_lexed_bytes);
    V35A_E("classified_sum_bytes", sum7);
    V35A_E("residual_abs_bytes", sum7 >= g_v35a.expected_lexed_bytes ? (sum7 - g_v35a.expected_lexed_bytes) : (g_v35a.expected_lexed_bytes - sum7));
    V35A_E("files_entered", g_v35a.files_entered);
    V35A_E("active_code_bytes", g_v35a.bytes[V35A_BC_ACTIVE]);
    V35A_E("block_cmt_bytes", g_v35a.bytes[V35A_BC_BCMT]);
    V35A_E("line_cmt_bytes", g_v35a.bytes[V35A_BC_LCMT]);
    V35A_E("ws_nl_bytes", g_v35a.bytes[V35A_BC_WS]);
    V35A_E("skip_if_bytes", g_v35a.bytes[V35A_BC_SKIP]);
    V35A_E("str_char_bytes", g_v35a.bytes[V35A_BC_STR]);
    V35A_E("directive_bytes", g_v35a.bytes[V35A_BC_DIR]);
    V35A_E("bcmt_inblock_bytes", g_v35a.bcmt_inblock_bytes);
    V35A_E("bcmt_warp_bytes", g_v35a.bcmt_warp_bytes);
    V35A_E("lcmt_inblock_bytes", g_v35a.lcmt_inblock_bytes);
    V35A_E("lcmt_warp_bytes", g_v35a.lcmt_warp_bytes);
    V35A_E("str_inline_bytes", g_v35a.str_inline_bytes);
    V35A_E("str_rare_bytes", g_v35a.str_rare_bytes);
    V35A_E("char_inline_bytes", g_v35a.char_inline_bytes);
    V35A_E("char_rare_bytes", g_v35a.char_rare_bytes);
    V35A_E("raw_hex_src_bytes", g_v35a.raw_hex_src_bytes);
    V35A_E("raw_dec_src_bytes", g_v35a.raw_dec_src_bytes);
    V35A_E("splice_bytes", g_v35a.splice_bytes);
    V35A_E("dir_inter_ws_bytes", g_v35a.dir_inter_ws_bytes);
    V35A_E("iter_total", g_v35a.iter_total);
    V35A_E("iter_full64_clean", g_v35a.iter_full64_clean);
    V35A_E("iter_full64_all_word", g_v35a.iter_full64_all_word);
    V35A_E("iter_full64_inblock_cmt_only", g_v35a.iter_full64_inblock_cmt_only);
    V35A_E("inblock_bc_absorbed", g_v35a.inblock_bc_absorbed);
    V35A_E("inblock_lc_absorbed", g_v35a.inblock_lc_absorbed);
    V35A_E("inner_restarts_total", inner_restarts);
    V35A_E("restart_bc_warp_pre_empty", g_v35a.restart_bc_warp_pre_empty);
    V35A_E("restart_bc_warp_after_emit", g_v35a.restart_bc_warp_after_emit);
    V35A_E("restart_dir_pre_empty", g_v35a.restart_dir_pre_empty);
    V35A_E("restart_dir_after_emit", g_v35a.restart_dir_after_emit);
    V35A_E("restart_str_inline_post4", g_v35a.restart_str_inline_post4);
    V35A_E("restart_str_rare_post1", g_v35a.restart_str_rare_post1);
    V35A_E("restart_char_inline_post5", g_v35a.restart_char_inline_post5);
    V35A_E("restart_char_rare_post1", g_v35a.restart_char_rare_post1);
    V35A_E("restart_line_cmt_rare_post1", g_v35a.restart_line_cmt_rare_post1);
    V35A_E("restart_div_slash_rare_post1", g_v35a.restart_div_slash_rare_post1);
    V35A_E("restart_bslash_splice_post1", g_v35a.restart_bslash_splice_post1);
    V35A_E("restart_stray_rare_post1", g_v35a.restart_stray_rare_post1);
    V35A_E("restart_op_boundary_rewind", g_v35a.restart_op_boundary_rewind);
    V35A_E("restart_dir_stop_from_bc", g_v35a.restart_dir_stop_from_bc);
    V35A_E("bc_warp_chained_bc", g_v35a.bc_warp_chained_bc);
    V35A_E("bc_warp_chained_lc", g_v35a.bc_warp_chained_lc);
    V35A_E("bc_warp_chained_dir", g_v35a.bc_warp_chained_dir);
    V35A_E("lex_tile_calls", g_v35a.lex_tile_calls);
    V35A_E("core_calls_total", g_v35a.core_calls_total);
    V35A_E("core_exit_dir_stop", g_v35a.core_exit_dir_stop);
    V35A_E("core_exit_eof", g_v35a.core_exit_eof);
    V35A_E("core_exit_tile_full", g_v35a.core_exit_tile_full);
    V35A_E("core_exit_step4096", g_v35a.core_exit_step4096);
    V35A_E("core_exit_short32", g_v35a.core_exit_short32);
    V35A_E("core_exit_other", g_v35a.core_exit_other);
    V35A_E("tile_end_cold_calls", g_v35a.tile_end_cold_calls);
    V35A_E("tile_end_prefix_rewinds", g_v35a.tile_end_prefix_rewinds);
    V35A_E("short_step_triggers", g_v35a.short_step_triggers);
    V35A_E("raw_probe_calls", g_v35a.raw_probe_calls);
    V35A_E("raw_probe_hits_hex", g_v35a.raw_probe_hits_hex);
    V35A_E("raw_probe_hits_dec", g_v35a.raw_probe_hits_dec);
    V35A_E("raw_probe_false_pos", g_v35a.raw_probe_false_pos);
    V35A_E("emit_chunks_total", g_v35a.emit_chunks_total);
    V35A_E("emit_tokens_total", g_v35a.emit_tokens_total);
    V35A_E("emit_ntok_0", g_v35a.emit_ntok_0);
    V35A_E("emit_ntok_1_16", g_v35a.emit_ntok_1_16);
    V35A_E("emit_ntok_17_32", g_v35a.emit_ntok_17_32);
    V35A_E("emit_ntok_33_48", g_v35a.emit_ntok_33_48);
    V35A_E("emit_ntok_49_64", g_v35a.emit_ntok_49_64);
    V35A_E("emit_multi_char_ops", g_v35a.emit_multi_char_ops);
    V35A_E("emit_adj_op_slow_path", g_v35a.emit_adj_op_slow_path);
    V35A_E("emit_hi_mask_nonzero", g_v35a.emit_hi_mask_nonzero);
    V35A_E("skip_if_calls", g_v35a.skip_if_calls);
    V35A_E("skip_if_blocks64", g_v35a.skip_if_blocks64);
    V35A_E("skip_if_fast_blocks64", g_v35a.skip_if_fast_blocks64);
    V35A_E("skip_if_event_blocks64", g_v35a.skip_if_event_blocks64);
    V35A_E("skip_if_bc_warp_blocks128", g_v35a.skip_if_bc_warp_blocks128);
    V35A_E("skip_if_hashes", g_v35a.skip_if_hashes);
    V35A_E("skip_if_line_stops", g_v35a.skip_if_line_stops);
    V35A_E("skip_if_quotes_in_line_stops", g_v35a.skip_if_quotes_in_line_stops);
    V35A_E("rewind_core_exit_bytes", g_v35a.rewind_core_exit_bytes);
    V35A_E("rewind_op_boundary_bytes", g_v35a.rewind_op_boundary_bytes);
    V35A_E("rewind_prefix_bytes", g_v35a.rewind_prefix_bytes);
    V35A_E("rewind_splice_bytes", g_v35a.rewind_splice_bytes);
#undef V35A_E

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd >= 0)
    {
        (void)write(fd, out, p);
        (void)close(fd);
    }
}
