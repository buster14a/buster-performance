// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Included only in the two disposable Wavefront drivers. Frame a token at a time
// before structuring or restoring spelled integers. No printf on the fast entry.
#pragma once

static bool probe_write(const uint8_t* data, uint32_t length)
{
    uint32_t offset = 0;
    bool ok = true;
    while (ok && offset < length)
    {
        const long n = wf_sys_write_raw(1, data + offset, length - offset);
        if (n > 0)
        {
            offset += (uint32_t)n;
        }
        else
        {
            ok = n == -EINTR;
        }
    }
    return ok;
}

// Columns are the C17 preprocessing token class and exact bytes. Only the
// observer's documented input domain is supported. Never compare a truncation.
static bool probe_tile(const WfEngine* eng, uint32_t first, uint32_t end)
{
    const WfTile* const tile = eng->tile;
    bool ok = first <= end;
    for (uint32_t i = first; ok && i < end; i += 1)
    {
        const uint8_t k = tile->kind[i];
        const uint32_t d = tile->data[i];
        const WfPpTok t = {
            .kind = k,
            .data = d,
        };
        uint8_t row[65536 + 64];
        uint8_t* const text = row + 2;
        uint32_t n = k == WF_TOK_STR ? wf_pp_str_prefix_cold(eng, d, text) : 0;
        uint32_t count = wf_pp_spell_tok_cold(eng, &t, text + n, 65536);
        // Wavefront encodes an ellipsis as three dot entries. Require the exact
        // contiguous source spelling and offsets, not just three matching kinds.
        if (k == WF_TOK_DOT && end - i >= 3 && tile->kind[i + 1] == k && tile->kind[i + 2] == k &&
            (uint64_t)d + 3 <= eng->src_arena_cap && tile->data[i + 1] == d + 1 && tile->data[i + 2] == d + 2 &&
            !memcmp(eng->src + d, "...", 3))
        {
            memcpy(text, "...", 3);
            count = 3;
            i += 2;
        }
        n += count;
        const bool word = k == WF_TOK_IDENT || k == WF_TOK_MACRO_IDENT || (k >= WF_TOK_KW_FIRST && k <= WF_TOK_KW_LAST);
        const bool number = k == WF_TOK_INT || k == WF_TOK_INT64 || k == WF_TOK_FLOAT || k == WF_TOK_SPELL || k == WF_TOK_PP_NUMBER;
        if (word)
        {
            row[0] = 'I';
        }
        else if (number)
        {
            const bool character = count > 0 && (text[0] == '\'' || (count > 1 && text[1] == '\''));
            row[0] = character ? 'C' : 'N';
        }
        else
        {
            row[0] = k == WF_TOK_STR ? 'S' : 'P';
        }
        row[1] = '\t';
        text[n] = '\n';
        ok = count > 0 && count < 65535 && k != WF_TOK_STRAY && memchr(text, '\n', n) == NULL &&
             memchr(text, 0, n) == NULL && probe_write(row, n + 3);
    }
    return ok;
}
