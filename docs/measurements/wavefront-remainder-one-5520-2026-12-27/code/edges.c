// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Remainder by one around calls, volatile lvalues, signed limits, narrower operands and 128-bit helpers.
typedef unsigned long long U;
typedef long long S;
typedef unsigned __int128 W;

static volatile S source;
static volatile U effects;
static volatile U divisor = 1u;
static volatile S negative = -1;
static volatile U higher = 4294967297ull;
static volatile W big;

__attribute__((noinline)) S read_once(void)
{
    effects += 1u;
    return source;
}

S call_for_effect(void)
{
    return read_once() % 1;
}

U read_for_effect(void)
{
    return (U)source % 1u;
}

S keep_divide(S x, S y)
{
    return (x / y) % 1;
}

S keep_negative(S x)
{
    return x % -1;
}

static inline S signed_by(S x, S y)
{
    return x % y;
}

static inline U trim(U n, U size)
{
    return n - n % size;
}

static inline W wide(W x, W size)
{
    return x % size;
}

static int check(S x, U i)
{
    source = x;
    effects = 0u;
    const U u = (U)x;
    const int v = (int)(u & 1023u);
    const signed char c = (signed char)((v & 255) - 128);
    const unsigned short h = (unsigned short)(u & 65535u);
    int failed = 0;
    failed |= call_for_effect() != 0 || effects != 1u;
    failed |= read_for_effect() != 0;
    failed |= keep_divide(x, 3) != 0;
    failed |= signed_by(x, 1) != 0;
    failed |= signed_by(x, 257) != x % (S)(divisor + 256);
    failed |= x / 1 != x || u / 1u != u;
    failed |= c % 1 != 0 || h % 1 != 0;
    failed |= trim(u, 1) != u || trim(u, 4294967297ull) != u - u % higher;
    failed |= trim(u, divisor) != u;
    failed |= signed_by(x, (unsigned)4294967297ull) != 0;
    if (i != 0u)
    {
        failed |= keep_negative(x) != x % negative;
    }
    const U before = effects;
    const S r = (effects++, x) % 1;
    failed |= r != 0 || effects != before + 1u;
    big = ((W)u << 77) | (W)u;
    const W copy = big;
    failed |= wide(copy, 1) != 0;
    failed |= wide(copy, (W)higher) != copy % (W)4294967297ull;
    return failed;
}

int main(void)
{
    static const S edge[] = { -9223372036854775807ll - 1, -4294967297ll, -515, -1, 0, 1, 257, 4294967297ll, 9223372036854775807ll };
    int failed = 0;
    for (U i = 0; i < sizeof(edge) / sizeof(edge[0]); i += 1u)
    {
        if (check(edge[i], i))
        {
            failed = (int)i + 1;
        }
    }
    return failed;
}
