static uint32_t old_walk(const WfTile* tile, uint32_t cur, uint32_t decl_end, uint32_t* out)
{
    const uint8_t* const kinds = tile->kind;
    const WfTile* const eng_tile = tile;
uint32_t hdr_end = cur;
uint32_t item_end = cur;
uint32_t pd = 0u;
uint32_t br = 0u;
uint32_t bd = 0u;
bool saw_assign = false;
while (item_end < decl_end)
{
    const uint8_t k = kinds[item_end];
    if (k == WF_TOK_LPAREN)
    {
        pd += 1u;
    }
    else if (k == WF_TOK_RPAREN && pd > 0u)
    {
        pd -= 1u;
    }
    else if (k == WF_TOK_LBRACKET)
    {
        br += 1u;
    }
    else if (k == WF_TOK_RBRACKET && br > 0u)
    {
        br -= 1u;
    }
    else if (k == WF_TOK_LBRACE)
    {
        if (saw_assign && pd == 0u && br == 0u && bd == 0u)
        {
            // Jump straight across `{ ... }` initializer using Stage-3A AVX-512 rbrace_b0_mask!
            const uint32_t rb = wf_next_bit(eng_tile->rbrace_b0_mask, item_end, decl_end);
            item_end = rb < decl_end ? rb + 1u : decl_end;
            continue;
        }
        bd += 1u;
    }
    else if (k == WF_TOK_RBRACE && bd > 0u)
    {
        bd -= 1u;
    }
    else if (pd == 0u && br == 0u && bd == 0u)
    {
        if (k == WF_TOK_ASSIGN && !saw_assign)
        {
            hdr_end = item_end;
            saw_assign = true;
        }
        else if (k == WF_TOK_COMMA || k == WF_TOK_SEMI)
        {
            if (!saw_assign)
            {
                hdr_end = item_end;
            }
            break;
        }
    }
    item_end += 1u;
}
if (!saw_assign && item_end == decl_end)
{
    hdr_end = item_end;
}
    *out = hdr_end;
    return item_end;
}
