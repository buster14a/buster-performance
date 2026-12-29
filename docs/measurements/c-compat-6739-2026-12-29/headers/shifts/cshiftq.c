// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplemental differential controls for #6832: 64-bit lane shifts with emmintrin.h.
// Variable counts use _mm_sll_epi64/_mm_srl_epi64 because the immediate forms require a constant.
#include <emmintrin.h>

typedef union Lanes Lanes;
union Lanes
{
    __m128i v;
    unsigned long long q[2];
};

_Static_assert(sizeof(unsigned long long) == 8 && sizeof(Lanes) == 16, "LP64 SSE2 64-bit lanes");

#if BUSTER_CASE == 1
int main(void)
{
    Lanes in = { .q = { 0x0123456789ABCDEFULL, 0xFEDCBA9876543210ULL } }, l, r;
    l.v = _mm_slli_epi64(in.v, 0); r.v = _mm_srli_epi64(in.v, 0);
    return l.q[0] != 0x0123456789ABCDEFULL || l.q[1] != 0xFEDCBA9876543210ULL || r.q[0] != 0x0123456789ABCDEFULL || r.q[1] != 0xFEDCBA9876543210ULL;
}
#elif BUSTER_CASE == 2
int main(void)
{
    Lanes in = { .q = { 0x0123456789ABCDEFULL, 0xFEDCBA9876543210ULL } }, l, r;
    l.v = _mm_slli_epi64(in.v, 1); r.v = _mm_srli_epi64(in.v, 1);
    return l.q[0] != 0x02468ACF13579BDEULL || l.q[1] != 0xFDB97530ECA86420ULL || r.q[0] != 0x0091A2B3C4D5E6F7ULL || r.q[1] != 0x7F6E5D4C3B2A1908ULL;
}
#elif BUSTER_CASE == 3
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, vecs[2], l, r;
    unsigned i = 0, j = 0;
    vecs[0].v = in.v; vecs[1].v = in.v;
    l.v = _mm_slli_epi64(vecs[i++].v, 7); r.v = _mm_srli_epi64(vecs[j++].v, 7);
    return i != 1 || j != 1 || l.q[0] != 0x0000000000000080ULL || l.q[1] != 0x0000004000000080ULL || r.q[0] != 0x0100000000000000ULL || r.q[1] != 0x0080000001000000ULL;
}
#elif BUSTER_CASE == 4
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, l, r;
    l.v = _mm_slli_epi64(in.v, 31); r.v = _mm_srli_epi64(in.v, 31);
    return l.q[0] != 0x0000000080000000ULL || l.q[1] != 0x4000000080000000ULL || r.q[0] != 0x0000000100000000ULL || r.q[1] != 0x0000000080000001ULL;
}
#elif BUSTER_CASE == 5
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, l, r;
    l.v = _mm_slli_epi64(in.v, 32); r.v = _mm_srli_epi64(in.v, 32);
    return l.q[0] != 0x0000000100000000ULL || l.q[1] != 0x8000000100000000ULL || r.q[0] != 0x0000000080000000ULL || r.q[1] != 0x0000000040000000ULL;
}
#elif BUSTER_CASE == 6
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, l, r;
    l.v = _mm_slli_epi64(in.v, 63); r.v = _mm_srli_epi64(in.v, 63);
    return l.q[0] != 0x8000000000000000ULL || l.q[1] != 0x8000000000000000ULL || r.q[0] != 0x0000000000000001ULL || r.q[1] != 0ULL;
}
#elif BUSTER_CASE == 7
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, l, r;
    l.v = _mm_slli_epi64(in.v, 64); r.v = _mm_srli_epi64(in.v, 64);
    return (l.q[0] | l.q[1] | r.q[0] | r.q[1]) != 0;
}
#elif BUSTER_CASE == 8
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, out;
    unsigned long long bad = 0;
    out.v = _mm_slli_epi64(in.v, 65); bad |= out.q[0] | out.q[1]; out.v = _mm_srli_epi64(in.v, 65); bad |= out.q[0] | out.q[1];
    out.v = _mm_slli_epi64(in.v, 127); bad |= out.q[0] | out.q[1]; out.v = _mm_srli_epi64(in.v, 127); bad |= out.q[0] | out.q[1];
    out.v = _mm_slli_epi64(in.v, 255); bad |= out.q[0] | out.q[1]; out.v = _mm_srli_epi64(in.v, 255); bad |= out.q[0] | out.q[1];
    return bad != 0;
}
#elif BUSTER_CASE == 9
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, cnt = { .q = { 0, 0x123456789ABCDEF0ULL } }, l, r;
    l.v = _mm_sll_epi64(in.v, cnt.v); r.v = _mm_srl_epi64(in.v, cnt.v);
    return l.q[0] != 0x8000000000000001ULL || l.q[1] != 0x4000000080000001ULL || r.q[0] != 0x8000000000000001ULL || r.q[1] != 0x4000000080000001ULL;
}
#elif BUSTER_CASE == 10
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, cnt = { .q = { 1, 0x123456789ABCDEF0ULL } }, l, r;
    l.v = _mm_sll_epi64(in.v, cnt.v); r.v = _mm_srl_epi64(in.v, cnt.v);
    return l.q[0] != 0x0000000000000002ULL || l.q[1] != 0x8000000100000002ULL || r.q[0] != 0x4000000000000000ULL || r.q[1] != 0x2000000040000000ULL;
}
#elif BUSTER_CASE == 11
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, cnt = { .q = { 7, 0x123456789ABCDEF0ULL } }, l, r;
    l.v = _mm_sll_epi64(in.v, cnt.v); r.v = _mm_srl_epi64(in.v, cnt.v);
    return l.q[0] != 0x0000000000000080ULL || l.q[1] != 0x0000004000000080ULL || r.q[0] != 0x0100000000000000ULL || r.q[1] != 0x0080000001000000ULL;
}
#elif BUSTER_CASE == 12
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, vecs[2], cnt = { .q = { 31, 0x123456789ABCDEF0ULL } }, cs[2], l, r;
    unsigned vi = 0, vj = 0, ci = 0, cj = 0;
    vecs[0].v = in.v; vecs[1].v = in.v; cs[0].v = cnt.v; cs[1].v = cnt.v;
    l.v = _mm_sll_epi64(vecs[vi++].v, cs[ci++].v); r.v = _mm_srl_epi64(vecs[vj++].v, cs[cj++].v);
    return vi != 1 || vj != 1 || ci != 1 || cj != 1 || l.q[0] != 0x0000000080000000ULL || l.q[1] != 0x4000000080000000ULL || r.q[0] != 0x0000000100000000ULL || r.q[1] != 0x0000000080000001ULL;
}
#elif BUSTER_CASE == 13
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, cnt = { .q = { 32, 0x123456789ABCDEF0ULL } }, l, r;
    l.v = _mm_sll_epi64(in.v, cnt.v); r.v = _mm_srl_epi64(in.v, cnt.v);
    return l.q[0] != 0x0000000100000000ULL || l.q[1] != 0x8000000100000000ULL || r.q[0] != 0x0000000080000000ULL || r.q[1] != 0x0000000040000000ULL;
}
#elif BUSTER_CASE == 14
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, cnt = { .q = { 63, 0x123456789ABCDEF0ULL } }, l, r;
    l.v = _mm_sll_epi64(in.v, cnt.v); r.v = _mm_srl_epi64(in.v, cnt.v);
    return l.q[0] != 0x8000000000000000ULL || l.q[1] != 0x8000000000000000ULL || r.q[0] != 0x0000000000000001ULL || r.q[1] != 0ULL;
}
#elif BUSTER_CASE == 15
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, cnt = { .q = { 64, 0 } }, l, r;
    l.v = _mm_sll_epi64(in.v, cnt.v); r.v = _mm_srl_epi64(in.v, cnt.v);
    return (l.q[0] | l.q[1] | r.q[0] | r.q[1]) != 0;
}
#elif BUSTER_CASE == 16
int main(void)
{
    Lanes in = { .q = { 0x8000000000000001ULL, 0x4000000080000001ULL } }, cnts[4] = { { .q = { 65, 0 } }, { .q = { 127, 0 } }, { .q = { 255, 0 } }, { .q = { 0x100000001ULL, 0 } } }, out; unsigned long long bad = 0;
    for (unsigned i = 0; i < 4; ++i)
    {
        out.v = _mm_sll_epi64(in.v, cnts[i].v); bad |= out.q[0] | out.q[1];
        out.v = _mm_srl_epi64(in.v, cnts[i].v); bad |= out.q[0] | out.q[1];
    }
    return bad != 0;
}
#else
#error "define BUSTER_CASE to 1..16"
#endif
