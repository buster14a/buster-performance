// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// G. C preprocessor Boolean clauses and the interval controlled by them.
// No assumed file names, declaration shapes or identifier spellings.
// No persistent data. Zero result -> resume the general engine at the
// original '#'. Never do lookups until the whole expression is proved.
typedef struct GuardWord GuardWord;
struct GuardWord
{
    uint16_t start;
    uint8_t size;
    uint8_t negate;
    uint8_t disjoin;
};

static inline uint64_t guard_word_bytes(__m512i v)
{
    const __m512i lower = _mm512_or_si512(v, _mm512_set1_epi8(32));
    const __mmask64 a = _mm512_cmplt_epu8_mask(_mm512_sub_epi8(lower, _mm512_set1_epi8('a')), _mm512_set1_epi8(26));
    const __mmask64 d = _mm512_cmplt_epu8_mask(_mm512_sub_epi8(v, _mm512_set1_epi8('0')), _mm512_set1_epi8(10));
    return (uint64_t)(a | d | wf_name_mark_mask(v));
}

static inline uint32_t guard_ws(const uint8_t* src, uint32_t i)
{
    if (src[i] == ' ' || src[i] == '\t')
    {
        const __m128i x = _mm_loadu_si128((const void*)(src + i));
        const __m128i ws = _mm_or_si128(_mm_cmpeq_epi8(x, _mm_set1_epi8(' ')), _mm_cmpeq_epi8(x, _mm_set1_epi8('\t')));
        i += _tzcnt_u32(~(uint32_t)_mm_movemask_epi8(ws));
    }
    return i;
}

// Read !? defined(identifier) ( (&& or ||) !? defined(identifier) )*
// in bounded slices. The grammar is deliberately closed. Comments,
// splices, other operators, identifiers over 63 bytes and all ambiguous
// token boundaries transfer to the unchanged full parser. SRC_PAD is 256.
BUSTER_WF_WARM_FE
static uint32_t guard_read(WfEngine* eng, const uint8_t* src, uint32_t available)
{
    GuardWord clause[8];
    uint32_t i = 0;
    uint32_t count = 0;
    uint32_t take = 0;
    while (count < 8 && i < available)
    {
        const bool negate = src[i] == '!';
        i = negate ? guard_ws(src, i + 1u) : i;
        if (memcmp(src + i, "defined(", 8) != 0)
        {
            break;
        }
        i += 8u;
        const __m512i text = _mm512_loadu_si512(src + i);
        const uint64_t words = guard_word_bytes(text);
        const uint32_t size = (uint32_t)_tzcnt_u64(~words);
        if (!size || size >= 64u || (unsigned)(src[i] - '0') <= 9u || src[i + size] != ')')
        {
            break;
        }
        const uint32_t end = guard_ws(src, i + size + 1u);
        if (end >= available)
        {
            break;
        }
        const uint8_t kind = src[end];
        clause[count++] = (GuardWord){ (uint16_t)i, (uint8_t)size, (uint8_t)negate, (uint8_t)(kind == '|') };
        if (kind == '\n')
        {
            bool yes = true;
            bool final = false;
            for (uint32_t j = 0u; j < count && !final; ++j)
            {
                const GuardWord c = clause[j];
                if (yes)
                {
                    yes = wf_is_macro_defined_src(eng, src + c.start, c.size) != c.negate;
                }
                if (c.disjoin)
                {
                    final = yes;
                    yes = true;
                }
            }
            take = ((end + 1u) << 1) | (uint32_t)yes;
            break;
        }
        if ((kind != '&' && kind != '|') || src[end + 1u] != kind)
        {
            break;
        }
        i = guard_ws(src, end + 2u);
    }
    return take;
}

#ifndef BUSTER_WF_GUARD_ONLY
// A skipped interval with no translation-phase hazards and no interior
// conditional. Collect directive boundaries 64 bytes at a time. On any
// unsupported text the general scanner restarts with all state intact.
BUSTER_WF_WARM_FE
static uint64_t guard_close(WfEngine* eng, uint64_t start, uint64_t len)
{
    const uint8_t* const s = eng->src;
    uint64_t end = 0;
    uint64_t at = start;
    bool ok = start && s[start - 1u] == '\n';
    for (unsigned j = 0; j < 4u && ok && !end && at < len; ++j, at += 64u)
    {
        const __m512i v = _mm512_loadu_si512(s + at);
        const __m512i prev = _mm512_loadu_si512(s + at - 1u);
        uint64_t marks = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('#'));
        uint64_t bad = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('/')) |
                       _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('\\')) |
                       _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('"')) |
                       _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('\'')) |
                       _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('%')) |
                       _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('?')) |
                       _mm512_cmpeq_epi8_mask(v, _mm512_setzero_si512()) |
                       _mm512_movepi8_mask(v);
        bad |= marks & ~(uint64_t)_mm512_cmpeq_epi8_mask(prev, _mm512_set1_epi8('\n'));
        while (marks && ok)
        {
            uint64_t h = at + _tzcnt_u64(marks);
            marks = _blsr_u64(marks);
            if ((bad & ((UINT64_C(1) << (h - at)) | ((UINT64_C(1) << (h - at)) - 1u))) || h + 7u > len)
            {
                ok = false;
            }
            else if (!memcmp(s + h, "#endif\n", 7))
            {
                end = h + 7u;
                break;
            }
            else if (memcmp(s + h, "#define ", 8) && memcmp(s + h, "#undef ", 7))
            {
                ok = false;
            }
        }
        ok = ok && bad == 0;
    }
    if (end && eng->inc_depth > 0u && eng->pp_if_depth <= eng->inc_stack[eng->inc_depth].if_depth_base)
    {
        wf_hdr_guard_note_cold(eng, end, false, false);
    }
    return end;
}
#endif
