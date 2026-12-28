// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See Buster's licensing terms.
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdlib.h>
#include <immintrin.h>
#include <buster/compiler/engine.h>

// One role per bit. An identifier can also occupy a field-name position.
// Clamp every larger token to INC, which cannot start or end this grammar.
static const uint8_t wf_pair_roles[128] __attribute__((aligned(64))) = {
    224, 227, 225, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224,
    224, 240, 224, 240, 224, 240, 240, 240, 224, 224, 228, 228, 224, 224, 224, 224,
    232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 224, 224, 232, 232, 232,
    232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 224, 224, 224,
    224, 227, 225, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224,
    224, 240, 224, 240, 224, 240, 240, 224, 224, 224, 228, 228, 224, 224, 224, 224,
    232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 224, 224, 232, 232, 232,
    232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 232, 224, 224, 224,
};

// Index by bits 3 and 5 of three odd tokens. 0 can stop, 1 can
// select a member and 2 or 3 can apply a binary operator. Check the
// complete role of every consumed byte, including the terminal, before
// using the plan. No projected key alone can prove acceptance.
static const uint64_t wf_pair_rules[64] __attribute__((aligned(64))) = {
    UINT64_C(0x0000000000003021), UINT64_C(0x0000000010026461), UINT64_C(0x0000000010016821), UINT64_C(0x0000000010016821),
    UINT64_C(0x0000000000003021), UINT64_C(0x000010020402a4a1), UINT64_C(0x000010020401a821), UINT64_C(0x000010020401a821),
    UINT64_C(0x0000000000003021), UINT64_C(0x000010010802a461), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f),
    UINT64_C(0x0000000000003021), UINT64_C(0x000010010802a461), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f),
    UINT64_C(0x0000000000003021), UINT64_C(0x0000000010026461), UINT64_C(0x0000000010016821), UINT64_C(0x0000000010016821),
    UINT64_C(0x0000000000003021), UINT64_C(0x100204020402e4e1), UINT64_C(0x100204020401e821), UINT64_C(0x100204020401e821),
    UINT64_C(0x0000000000003021), UINT64_C(0x100204010802e461), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f),
    UINT64_C(0x0000000000003021), UINT64_C(0x100204010802e461), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f),
    UINT64_C(0x0000000000003021), UINT64_C(0x0000000010026461), UINT64_C(0x0000000010016821), UINT64_C(0x0000000010016821),
    UINT64_C(0x0000000000003021), UINT64_C(0x100108020402e4a1), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f),
    UINT64_C(0x0000000000003021), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f),
    UINT64_C(0x0000000000003021), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f),
    UINT64_C(0x0000000000003021), UINT64_C(0x0000000010026461), UINT64_C(0x0000000010016821), UINT64_C(0x0000000010016821),
    UINT64_C(0x0000000000003021), UINT64_C(0x100108020402e4a1), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f),
    UINT64_C(0x0000000000003021), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f),
    UINT64_C(0x0000000000003021), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f), UINT64_C(0x000000000000001f),
};

// This is the proof used at the call site in beam3. The second version
// of the role table excludes comma as a terminator.
static unsigned plan(uint64_t k, uint32_t d_osp)
{
    const uint64_t rule = wf_pair_rules[_pext_u64(k, UINT64_C(0x0000280028002800))];
    const __m512i ix = _mm512_min_epu8(_mm512_castsi128_si512(_mm_cvtsi64_si128((int64_t)k)), _mm512_set1_epi8(63));
    const __m512i roles = _mm512_permutexvar_epi8(ix, _mm512_load_si512(wf_pair_roles + (d_osp & 0x40u)));
    const uint64_t have = (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(roles));
    const unsigned stop = (uint32_t)(rule >> 13) & 7u;
    const unsigned op = (uint32_t)(rule >> 5) & 7u;
    return (have & rule) == rule ? stop * 16u + op : 0u;
}

enum Class {OTHER, NAME, NUMBER, FIELD, BIN, DELIM, COMMA};

static unsigned group(uint8_t kind)
{
    unsigned role = OTHER;
    if (kind == WF_TOK_IDENT)
    {
        role = NAME;
    }
    else if (kind == WF_TOK_INT)
    {
        role = NUMBER;
    }
    else if (kind == WF_TOK_DOT || kind == WF_TOK_ARROW)
    {
        role = FIELD;
    }
    else if (kind >= WF_TOK_BINOP_FIRST && kind <= WF_TOK_BINOP_LAST && kind != WF_TOK_LOR && kind != WF_TOK_LAND)
    {
        role = BIN;
    }
    else if (kind == WF_TOK_RPAREN || kind == WF_TOK_RBRACE || kind == WF_TOK_RBRACKET || kind == WF_TOK_SEMI)
    {
        role = DELIM;
    }
    else if (kind == WF_TOK_COMMA)
    {
        role = COMMA;
    }
    return role;
}

static unsigned read_expression(const uint8_t* k, unsigned comma)
{
    unsigned expected = 0u;
    if (group(k[0]) == NAME || group(k[0]) == NUMBER)
    {
        unsigned op = 0u;
        for (unsigned i = 1u; i <= 7u; i += 2u)
        {
            unsigned next = group(k[i]);
            if (next == DELIM || (!comma && next == COMMA))
            {
                expected = 16u * i + (op == 0u ? i : op);
                break;
            }
            if (i == 7u)
            {
                break;
            }
            unsigned operand = group(k[i + 1u]);
            if (next == BIN && op == 0u && (operand == NAME || operand == NUMBER))
            {
                op = i;
            }
            else if (next != FIELD || operand != NAME)
            {
                break;
            }
        }
    }
    return expected;
}

static uint8_t alphabet[8][256];
static unsigned lengths[8];
static uint64_t checked;
static uint64_t accepted;

static void visit(unsigned pos, uint8_t* k)
{
    if (pos == 8u)
    {
        uint64_t bits;
        __builtin_memcpy(&bits, k, sizeof(bits));
        for (unsigned comma = 0u; comma < 2u; comma++)
        {
            unsigned expected = read_expression(k, comma);
            unsigned got = plan(bits, comma << 6);
            if (expected != got)
            {
                fprintf(stderr, "%016" PRIx64 " comma=%u got=%x expected=%x\n", bits, comma, got, expected);
                exit(1);
            }
            checked++;
            accepted += got != 0u;
        }
    }
    else
    {
        for (unsigned i = 0u; i < lengths[pos]; i++)
        {
            k[pos] = alphabet[pos][i];
            visit(pos + 1u, k);
        }
    }
}

// Two bytes can share a representative only if the independent parser
// and implementation see the same inputs at this position. Even lanes
// test name/number bits only. The first three odd lanes also supply two
// bits to PEXT. Include both comma modes and all 256 possible bytes.
static uint32_t key(uint8_t raw, unsigned pos)
{
    const unsigned ix = raw < 63u ? raw : 63u;
    const unsigned role = group(raw);
    const bool odd = (pos & 1u) != 0u;
    const unsigned part = odd ? 28u : 3u;
    const unsigned projected = odd && pos < 7u ? (raw & 40u) : 0u;
    const unsigned reference = odd ? (role >= FIELD ? role : OTHER) : (role == NAME || role == NUMBER ? role : OTHER);
    return reference | ((wf_pair_roles[ix] & part) << 4) |
           ((wf_pair_roles[64u + ix] & part) << 9) | (projected << 16);
}

int main(void)
{
    for (unsigned j = 0; j < 256u; j++)
    {
        const unsigned ix = j < 63u ? j : 63u;
        if ((wf_pair_roles[ix] & 224u) != 224u || (wf_pair_roles[64u + ix] & 224u) != 224u ||
            (wf_pair_roles[ix] & 31u) == 31u || (wf_pair_roles[64u + ix] & 31u) == 31u)
        {
            abort();
        }
    }
    for (unsigned i = 0; i < 8u; i++)
    {
        for (unsigned j = 0; j < 256u; j++)
        {
            unsigned r = 0;
            while (r < lengths[i] && key(alphabet[i][r], i) != key((uint8_t)j, i))
            {
                r++;
            }
            if (r == lengths[i])
            {
                alphabet[i][lengths[i]++] = (uint8_t)j;
            }
        }
    }
    uint8_t k[8];
    visit(0u, k);
    printf("%" PRIu64 " windows, %" PRIu64 " accepted, all matched\n", checked, accepted);
    return 0;
}
