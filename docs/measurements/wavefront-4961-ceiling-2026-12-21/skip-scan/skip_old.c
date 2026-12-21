BUSTER_WF_WARM_FE
// mode 1: the group's #if or #elif was false, so an #elif or #else at its level may take an arm. Otherwise the taken arm
// ended at an #else or #elif, named by its third byte ('s' or 'i'), and the skip runs to the group's #endif (#5294).
static uint64_t wf_warp_inactive_if(WfEngine* eng, uint64_t pos, uint64_t len, uint32_t mode)
{
    const bool allow_elif_else = mode == 1u;
    const uint8_t* const restrict src = eng->src;
    const uint64_t start_pos = pos;
    WfSkipLine skip_line = BUSTER_WF_SKIP_LINE_AT(pos);
    bool splice_check = false;
    uint32_t nest = 0u;
    // pp_skip_else bit n: the group n levels into the skip has had its #else (#5294); level 0 is the group being
    // skipped, which has when its taken arm ended at an #else. Deeper groups keep theirs in pp_skip_deep.
    if (__builtin_expect(!allow_elif_else, 0))
    {
        // Level 0's bit is read only here, after a taken arm; with allow_elif_else its #else ends the skip.
        eng->pp_skip_else = mode == 's' ? 1u : 0u;
        if (__builtin_expect(eng->pp_if_stack[eng->pp_if_depth & 63u] == 2u, 0))
        {
            // The taken arm that this #else or #elif ends was entered by an #else (#5294): the caller has just
            // popped its level, whose byte stays behind.
            wf_cond_else_misplaced_cold(eng, mode, true);
        }
    }
    bool in_bc = false;
    bool done = false;
    const __m512i vslash = _mm512_set1_epi8('/');
    const __m512i vstar = _mm512_set1_epi8('*');
    const __m512i vnl = _mm512_set1_epi8('\n');
    const __m512i vbs = _mm512_set1_epi8('\\');

    while (pos < len && !done)
    {
        if (BUSTER_UNLIKELY(in_bc))
        {
            uint64_t bc_pos = pos;
            pos = len;
            while (bc_pos < len)
            {
                const uint8_t* const b = src + bc_pos;
                const __mmask64 s0 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(b), vstar);
                const __mmask64 s1 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(b + 64u), vstar);
                const uint64_t lo = _mm512_mask_cmpeq_epi8_mask(s0, _mm512_loadu_si512(b + 1u), vslash);
                const uint64_t hi = _mm512_mask_cmpeq_epi8_mask(s1, _mm512_loadu_si512(b + 65u), vslash);
                if ((lo | hi) == 0u)
                {
                    bc_pos += 128u;
                    continue;
                }
                const uint32_t off = lo != 0u ? (uint32_t)_tzcnt_u64(lo) : 64u + (uint32_t)_tzcnt_u64(hi);
                pos = bc_pos + off + 2u;
                in_bc = false;
                break;
            }
            continue;
        }

        const __m512i cur = _mm512_loadu_si512(src + pos);
        const __m512i next = _mm512_loadu_si512(src + pos + 1u);
        const __m512i flags = wf_skip_events(cur, next);
        const uint64_t opens = _mm512_test_epi8_mask(flags, _mm512_set1_epi8(1));
        const uint64_t closes = _mm512_test_epi8_mask(flags, _mm512_set1_epi8(2));
        const uint64_t pairs = opens | closes;
        const uint64_t stops = _mm512_test_epi8_mask(flags, _mm512_set1_epi8(4 | 8 | 16 | 32));
        // A delimiter at lane 63 can overlap one in the next vector.
        const uint64_t overlaps = pairs & ((pairs >> 1) | (UINT64_C(1) << 63));
        if (BUSTER_LIKELY((overlaps | stops) == 0u))
        {
            in_bc = (opens > closes);
            pos += 64u;
            continue;
        }

        // Consume two bytes per matched pair. This distinguishes /*/ from
        // /**/ and never treats the closing slash as a second opener.
        const uint64_t line_stops = _mm512_test_epi8_mask(flags, _mm512_set1_epi8(4 | 16));
        const uint64_t events = opens | stops;
        uint64_t remaining = UINT64_MAX;
        bool jumped = false;
        while (!done)
        {
            const uint64_t ev = (in_bc ? closes : events) & remaining;
            if (ev == 0u)
            {
                break;
            }
            const uint32_t b = (uint32_t)__builtin_ctzll(ev);
            const uint64_t hpos = pos + b;
            if (in_bc || ((opens >> b) & 1u) != 0u)
            {
                in_bc = !in_bc;
                if (b >= 62u)
                {
                    pos = hpos + 2u;
                    jumped = true;
                    break;
                }
                remaining = UINT64_MAX << (b + 2u);
                continue;
            }
            if (((line_stops >> b) & 1u) != 0u)
            {
                // A quote or // rules out a directive for the rest of
                // this line. A slash or splice can extend it past LF.
                const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(cur, vnl);
                const uint64_t bs = (uint64_t)_mm512_cmpeq_epi8_mask(cur, vbs);
                const uint64_t slash = _mm512_cmpeq_epi8_mask(cur, vslash);
                const uint32_t after_off = b + 1u + (uint32_t)(src[hpos] == '/');
                const uint64_t nl_after = (after_off < 64u) ? (nl & (~UINT64_C(0) << after_off)) : 0u;
                if (nl_after != 0u)
                {
                    const uint32_t nb = (uint32_t)__builtin_ctzll(nl_after);
                    const uint64_t between = ((UINT64_C(1) << nb) - 1u) & (~UINT64_C(0) << after_off);
                    const uint64_t check_sp = (src[hpos] == '/') ? bs : ((uint64_t)slash | bs);
                    if ((check_sp & between) == 0u)
                    {
                        if (nb == 63u)
                        {
                            pos += 64u;
                            jumped = true;
                            break;
                        }
                        remaining = UINT64_MAX << (nb + 1u);
                        continue;
                    }
                }
                pos = (src[hpos] == '/') ? wf_warp_line(src, hpos + 2u, len) : wf_warp_directive_line(src, hpos, len);
                jumped = true;
                break;
            }
            remaining = ev & (ev - 1u);
            uint64_t q = hpos + 1u;
            uint8_t c0 = src[q];
            // A backslash may start a splice in the name (#5308), which the last branch below joins. A '%:' (#5303)
            // has its name after the ':'. A comment or form feed/vertical tab between '#' and the name is skipped
            // cold: phase 3 turns a comment into whitespace and counts both as horizontal whitespace.
            if (BUSTER_UNLIKELY(c0 != 'e' && c0 != 'i'))
            {
                bool gap = c0 == '\v' || c0 == '\f' || c0 == '/' || c0 == '\\';
                if (!gap)
                {
                    if (c0 != ' ' && c0 != '\t')
                    {
                        if (!(c0 == ':' && src[hpos] == '%'))
                        {
                            continue;
                        }
                        q += 1u;
                    }
                    while (q < len && (src[q] == ' ' || src[q] == '\t'))
                    {
                        q += 1u;
                    }
                    c0 = src[q];
                    gap = c0 == '\v' || c0 == '\f' || c0 == '/' || c0 == '\\';
                }
                if (gap)
                {
                    bool unclosed = false;
                    q = wf_skip_hash_gap_cold(src, q, len, &unclosed);
                    if (BUSTER_UNLIKELY(unclosed))
                    {
                        wf_fail_cold(eng, "unterminated comment");
                        pos = len;
                        done = true;
                        jumped = true;
                        break;
                    }
                    c0 = src[q];
                }
                if (c0 != 'e' && c0 != 'i' && c0 != '\\')
                {
                    continue;
                }
            }
            const uint32_t hash_class = wf_skip_hash_class(src, 0u, hpos);
            if (hash_class == 0u)
            {
                continue;
            }
            if (BUSTER_UNLIKELY(hash_class == 2u && skip_line.accept != hpos))
            {
                // Decided between blocks, so the event loop keeps its registers: the scan resumes at this '#' if
                // it starts a directive (accept), else just past it.
                pos = hpos;
                splice_check = true;
                jumped = true;
                break;
            }
            uint16_t d2 = 0u;
            if (q + 1u < len)
            {
                memcpy(&d2, src + q, 2u);
            }
            if (d2 == (uint16_t)('e' | ('n' << 8)) && q + 5u <= len && memcmp(src + q + 2u, "dif", 3u) == 0 && !wf_ident_char_lut[src[q + 5u]])
            {
                if (nest > 0u)
                {
                    nest -= 1u;
                }
                else
                {
                    pos = (BUSTER_LIKELY(q + 5u < len && src[q + 5u] == '\n')) ? (q + 6u) : wf_skip_dir_line_end_fast(src, q + 5u, len);
                    if (BUSTER_UNLIKELY(eng->inc_depth > 0u && allow_elif_else &&
                                         eng->pp_if_depth <= eng->inc_stack[eng->inc_depth].if_depth_base))
                    {
                        wf_hdr_guard_note_cold(eng, pos, false, false);
                    }
                    done = true;
                }
            }
            else if (d2 == (uint16_t)('i' | ('f' << 8)))
            {
                if (!wf_ident_char_lut[src[q + 2u]] ||
                    (q + 5u <= len && memcmp(src + q + 2u, "def", 3u) == 0 && !wf_ident_char_lut[src[q + 5u]]) ||
                    (q + 6u <= len && memcmp(src + q + 2u, "ndef", 4u) == 0 && !wf_ident_char_lut[src[q + 6u]]))
                {
                    nest += 1u;
                    if (__builtin_expect(nest < 64u, 1))
                    {
                        eng->pp_skip_else &= ~(UINT64_C(1) << nest);
                    }
                    else
                    {
                        (void)wf_skip_else_deep_cold(eng, nest, 0u);
                    }
                }
                else if (wf_splice_skip_name_cold(eng, q, hpos))
                {
                    pos = hpos;
                    jumped = true;
                    break;
                }
            }
            else if (d2 == (uint16_t)('e' | ('l' << 8)) && (nest != 0u || !allow_elif_else) && q + 4u <= len &&
                     (memcmp(src + q + 2u, "se", 2u) == 0 || memcmp(src + q + 2u, "if", 2u) == 0) && !wf_ident_char_lut[src[q + 4u]])
            {
                // An #else or #elif that the skip passes over: none may follow its group's #else (#5294).
                const bool is_else = src[q + 2u] == 's';
                bool seen;
                if (__builtin_expect(nest < 64u, 1))
                {
                    const uint64_t bit = UINT64_C(1) << nest;
                    seen = (eng->pp_skip_else & bit) != 0u;
                    eng->pp_skip_else |= is_else ? bit : 0u;
                }
                else
                {
                    seen = wf_skip_else_deep_cold(eng, nest, is_else ? 2u : 1u);
                }
                if (__builtin_expect(seen, 0))
                {
                    wf_cond_misplaced_cold(eng, is_else ? BUSTER_WF_COND_ELSE : BUSTER_WF_COND_ELIF, true);
                }
            }
            else if (nest == 0u && allow_elif_else && d2 == (uint16_t)('e' | ('l' << 8)))
            {
                if (q + 4u <= len && memcmp(src + q + 2u, "se", 2u) == 0 && !wf_ident_char_lut[src[q + 4u]])
                {
                    if (BUSTER_UNLIKELY(eng->inc_depth > 0u &&
                                         eng->pp_if_depth <= eng->inc_stack[eng->inc_depth].if_depth_base))
                    {
                        wf_hdr_guard_note_cold(eng, 0u, true, false);
                    }
                    if (eng->pp_if_depth < 64u)
                    {
                        eng->pp_if_stack[eng->pp_if_depth++] = 2u;
                    }
                    else
                    {
                        wf_fail_cold(eng, "preprocessor #if nesting depth exceeded");
                    }
                    wf_census_dir(eng, WF_CDIR_ELSE);
                    pos = (BUSTER_LIKELY(q + 4u < len && src[q + 4u] == '\n')) ? (q + 5u) : wf_skip_dir_line_end_fast(src, q + 4u, len);
                    done = true;
                }
                else if (q + 4u <= len && memcmp(src + q + 2u, "if", 2u) == 0 && !wf_ident_char_lut[src[q + 4u]])
                {
                    uint64_t el_end = len;
                    const bool cond_ok = wf_warp_eval_elif_cold(eng, q, len, &el_end);
                    pos = el_end;
                    if (BUSTER_UNLIKELY(eng->pp_if_counter_stop))
                    {
                        // It read __COUNTER__ while text waits (#5317): stop the lex at its '#' and evaluate it there
                        // once the text is expanded (wf_lex_resume_elif_cold).
                        eng->pp_if_counter_stop = false;
                        eng->pp_elif_resume = true;
                        eng->lex_stopped_at_dir = true;
                        pos = hpos;
                        done = true;
                    }
                    else if (cond_ok)
                    {
                        done = true;
                    }
                    else
                    {
                        jumped = true;
                        break;
                    }
                }
                else if (wf_splice_skip_name_cold(eng, q, hpos))
                {
                    pos = hpos;
                    jumped = true;
                    break;
                }
            }
            else if (wf_splice_skip_name_cold(eng, q, hpos))
            {
                pos = hpos;
                jumped = true;
                break;
            }
        }
        if (BUSTER_UNLIKELY(splice_check))
        {
            splice_check = false;
            const bool directive = wf_skip_hash_after_splice_cold(src, pos, &skip_line);
            skip_line.accept = directive ? pos : UINT64_MAX;
            pos += directive ? 0u : 1u;
        }
        if (!done && !jumped)
        {
            pos += 64u;
        }
    }
    if (__builtin_expect(!done, 0))
    {
        // The file ends inside the skipped group (#5294).
        wf_fail_cold(eng, "unterminated conditional directive");
    }
    const uint64_t out_pos = pos < len ? pos : len;
#if BUSTER_WF_ENABLE_TRACE
    if (BUSTER_UNLIKELY(eng->census != NULL))
    {
        if (out_pos > start_pos)
        {
            eng->census->skip_group_bytes += out_pos - start_pos;
            uint64_t nl = 0u;
            for (uint64_t si = start_pos; si < out_pos; si += 1u)
            {
                if (src[si] == '\n')
                {
                    nl += 1u;
                }
            }
            eng->census->skip_group_lines += nl;
        }
    }
#else
    BUSTER_UNUSED(start_pos);
#endif
    return out_pos;
}

