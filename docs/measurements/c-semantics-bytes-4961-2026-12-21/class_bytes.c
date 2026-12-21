// Checks the class-byte rules of buster's docs/c-semantics-bytes.md against the compiler's own types, with AVX-512:
//   - integer promotion as one vpermb and the usual arithmetic conversions (C17 6.3.1.8) as max / or / blend, for
//     every pair of 20 arithmetic types, against _Generic on `(A)0 + (B)0`;
//   - the rule for which integer conversions need no code when a value is held in 64 bits, extended as its own type
//     extends it, by brute force over the 8 x 8 pairs of 8-, 16-, 32- and 64-bit signed and unsigned types.
// Needs a host with AVX-512 VBMI.
//
//   clang -std=c17 -O1 -mavx512f -mavx512bw -mavx512vbmi -w class_bytes.c -o class_bytes && ./class_bytes
//
// A type's class byte: bits 5-3 are its tier (0 narrower than int, 1 32-bit, 2 64-bit, 3 128-bit, 4 float, 5 double,
// 6 long double), bit 0 unsigned, bit 1 long long, bit 2 complex. It prints the mismatch counts; both are 0.
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define TYPES(X) \
    X(_Bool, 0) X(char, 1) X(signed char, 2) X(unsigned char, 3) X(short, 4) X(unsigned short, 5) \
    X(int, 8) X(unsigned, 9) X(long, 16) X(unsigned long, 17) X(long long, 18) X(unsigned long long, 19) \
    X(__int128, 24) X(unsigned __int128, 25) X(float, 32) X(double, 40) X(long double, 48) \
    X(float _Complex, 36) X(double _Complex, 44) X(long double _Complex, 52)
#define TYPES2(X) \
    X(_Bool, 0) X(char, 1) X(signed char, 2) X(unsigned char, 3) X(short, 4) X(unsigned short, 5) \
    X(int, 8) X(unsigned, 9) X(long, 16) X(unsigned long, 17) X(long long, 18) X(unsigned long long, 19) \
    X(__int128, 24) X(unsigned __int128, 25) X(float, 32) X(double, 40) X(long double, 48) \
    X(float _Complex, 36) X(double _Complex, 44) X(long double _Complex, 52)
#define GEN(T, C) T: C,
#define CLASS_OF(e) _Generic((e), TYPES2(GEN) default: 63)
#define DECL(T, C) { C, CLASS_OF(+(T)0) },
static const uint8_t unary[][2] = { TYPES(DECL) };
enum { N = sizeof(unary) / sizeof(unary[0]) };
#define ROW_CELL(T, C) CLASS_OF((ROW_T)0 + (T)0),
static const uint8_t binary[N][N] = {
#define ROW_T _Bool
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T char
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T signed char
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T unsigned char
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T short
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T unsigned short
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T int
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T unsigned
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T long
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T unsigned long
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T long long
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T unsigned long long
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T __int128
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T unsigned __int128
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T float
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T double
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T long double
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T float _Complex
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T double _Complex
    { TYPES(ROW_CELL) },
#undef ROW_T
#define ROW_T long double _Complex
    { TYPES(ROW_CELL) },
#undef ROW_T
};
int main(void)
{
    int bad = 0;
    uint8_t promote_table[64];
    for (int i = 0; i < 64; i += 1) promote_table[i] = (uint8_t)(i < 8 ? 8 : i); // tier 0 -> int
    const __m512i promote = _mm512_loadu_si512(promote_table);
    uint8_t a[64] = { 0 }, b[64] = { 0 }, r[64];
    for (int i = 0; i < N; i += 1)
    {
        for (int j = 0; j < N; j += 1)
        {
            a[j] = unary[i][0];
            b[j] = unary[j][0];
        }
        const __m512i p = _mm512_permutexvar_epi8(_mm512_loadu_si512(a), promote);
        const __m512i q = _mm512_permutexvar_epi8(_mm512_loadu_si512(b), promote);
        const __m512i either = _mm512_or_si512(p, q);
        const __mmask64 same_tier = _mm512_testn_epi8_mask(_mm512_xor_si512(p, q), _mm512_set1_epi8(0x38));
        const __m512i joined = _mm512_mask_blend_epi8(same_tier, _mm512_max_epu8(p, q), either);
        const __m512i result = _mm512_or_si512(joined, _mm512_and_si512(either, _mm512_set1_epi8(4)));
        _mm512_storeu_si512(r, result);
        uint8_t pr[64];
        _mm512_storeu_si512(pr, p);
        if (pr[0] != unary[i][1]) { bad += 1; printf("promote %d: %d want %d\n", unary[i][0], pr[0], unary[i][1]); }
        for (int j = 0; j < N; j += 1)
        {
            if (r[j] != binary[i][j]) { bad += 1; printf("uac %d,%d: %d want %d\n", unary[i][0], unary[j][0], r[j], binary[i][j]); }
        }
    }
    printf("promotion and usual-arithmetic mismatches over %d x %d: %d\n", N, N, bad);
    // Integer conversions on canonically extended 64-bit values: code is needed exactly when the rule says so.
    // key = log2(bytes) << 1 | unsigned ; no code iff size_d > size_s or key_d == key_s (and _Bool destinations excluded).
    static const uint8_t keys[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    int conv_bad = 0;
    for (int s = 0; s < 8; s += 1)
    {
        for (int d = 0; d < 8; d += 1)
        {
            int differs = 0;
            for (int t = 0; t < 100000; t += 1)
            {
                uint64_t v = ((uint64_t)rand() << 40) ^ ((uint64_t)rand() << 20) ^ (uint64_t)rand();
                if (t < 64) v = UINT64_C(1) << t;
                if (t == 64) v = ~UINT64_C(0);
#define CANON(k, x) ((k) == 0 ? (uint64_t)(int64_t)(int8_t)(x) : (k) == 1 ? (uint64_t)(uint8_t)(x) : (k) == 2 ? (uint64_t)(int64_t)(int16_t)(x) : \
                     (k) == 3 ? (uint64_t)(uint16_t)(x) : (k) == 4 ? (uint64_t)(int64_t)(int32_t)(x) : (k) == 5 ? (uint64_t)(uint32_t)(x) : (uint64_t)(x))
                const uint64_t held = CANON(keys[s], v);        // the source value as its type holds it
                const uint64_t converted = CANON(keys[d], held); // C conversion to d, held canonically
                differs |= held != converted;
            }
            const int size_s = keys[s] >> 1, size_d = keys[d] >> 1;
            const int rule_nop = size_d == 3 || keys[d] == keys[s] || (size_d > size_s && ((keys[s] & 1) != 0 || (keys[d] & 1) == 0));
            if (rule_nop == differs) { conv_bad += 1; printf("conv %d->%d rule_nop %d differs %d\n", s, d, rule_nop, differs); }
        }
    }
    printf("integer conversion rule mismatches over 8 x 8: %d\n", conv_bad);
    return bad + conv_bad != 0;
}
