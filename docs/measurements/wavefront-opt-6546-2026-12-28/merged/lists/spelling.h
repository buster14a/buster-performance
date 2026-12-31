// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Independent trace for reconciling identifiers across builds. Insert only in
// disposable copies. The local index is used to deduplicate within one build.
// Compare function and parameter spelling, punctuation and literal values
// across builds. The reporter checks that no unsupported literal was observed.
#define BUSTER_VERIFY_LIST(fn_id_, offset_, length_) do { \
    const uint32_t buster_id = (fn_id_); \
    const uint32_t buster_off = (offset_); \
    const uint32_t buster_len = (length_); \
    const bool buster_borrowed = (buster_off & BUSTER_WF_LAZY_IN_TILE_BIT) != 0u; \
    const uint32_t buster_index = buster_off & BUSTER_WF_LAZY_OFF_MASK; \
    const uint8_t* const buster_k = (buster_borrowed ? eng->main_tile->kind_buf0 : eng->lazy_tok_k) + buster_index; \
    const uint32_t* const buster_d = (buster_borrowed ? eng->main_tile->data_buf0 : eng->lazy_tok_d) + buster_index; \
    fprintf(stderr, "wf_words %u %u %u %.*s", buster_id, buster_off, buster_len, (int)eng->ident_str_len[buster_id], \
            (const char*)wf_ident_ptr(eng, buster_id)); \
    for (uint32_t buster_i = 0u; buster_i < buster_len; ++buster_i) \
    { \
        const uint32_t buster_kind = buster_k[buster_i]; \
        fprintf(stderr, " %u", buster_kind); \
        if (buster_kind == WF_TOK_IDENT) \
        { \
            const uint32_t buster_word = buster_d[buster_i]; \
            fprintf(stderr, "=%.*s", (int)eng->ident_str_len[buster_word], (const char*)wf_ident_ptr(eng, buster_word)); \
        } \
        else if (buster_kind == WF_TOK_INT || buster_kind == WF_TOK_CHAR) \
        { \
            fprintf(stderr, "=%u", buster_d[buster_i]); \
        } \
        else if (buster_kind < WF_TOK_LPAREN) \
        { \
            fputs("=unsupported", stderr); \
        } \
    } \
    fputc('\n', stderr); \
} while (0)
