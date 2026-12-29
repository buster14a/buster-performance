/*
 * C23 _BitInt conformance probes.
 *
 * Compile with -std=c23 -DBUSTER_CASE=N for one independent case, N in 1..16.
 * Each case returns 0 if its feature works and nonzero otherwise.
 */

#if BUSTER_CASE == 1
/* Width 1: unsigned only, type identity, arithmetic, and wrap through conversion. */
typedef unsigned _BitInt(1) U1;

_Static_assert(_Generic((U1)1, unsigned _BitInt(1): 1, default: 0), "unsigned _BitInt(1) type");
_Static_assert(_Generic(+((U1)1), U1: 1, default: 0), "unary plus keeps U1");

int main(void)
{
    int failed = 0;
    U1 zero = 0;
    U1 one = 1;
    U1 cast_three = (U1)3;
    U1 wrap = 1;

    if (zero != 0) {
        failed = 1;
    }
    if (one != 1) {
        failed = 2;
    }
    if (cast_three != 1) {
        failed = 3;
    }
    if (one + one != 0 || one + 1 != 2) {
        failed = 4;
    }
    one += 1;
    if (one != 0) {
        failed = 5;
    }
    wrap += wrap;
    if (wrap != 0) {
        failed = 6;
    }
    wrap = 1;
    wrap++;
    if (wrap != 0) {
        failed = 7;
    }
    return failed;
}

#elif BUSTER_CASE == 2
/* Width 2: signed range, plain _BitInt signedness, arithmetic, unsigned wrap. */
typedef _BitInt(2) S2;
typedef signed _BitInt(2) Signed2;
typedef unsigned _BitInt(2) U2;

_Static_assert(_Generic((S2)0, _BitInt(2): 1, unsigned _BitInt(2): 0, default: 0), "plain _BitInt(2) is signed");
_Static_assert(_Generic((Signed2)0, _BitInt(2): 1, default: 0), "signed _BitInt(2) matches _BitInt(2)");
_Static_assert(_Generic(+((S2)0), S2: 1, default: 0), "unary plus keeps S2");
_Static_assert(_Generic((U2)0, unsigned _BitInt(2): 1, default: 0), "unsigned _BitInt(2) type");

int main(void)
{
    int failed = 0;
    S2 minimum = -2;
    S2 maximum = 1;
    S2 negative = -1;
    S2 sum = minimum + maximum;
    S2 converted = (S2)-1;
    U2 u = 3;

    if (minimum != -2) {
        failed = 1;
    }
    if (maximum != 1) {
        failed = 2;
    }
    if (negative >= 0) {
        failed = 3;
    }
    if (!(minimum < maximum)) {
        failed = 4;
    }
    if (sum != -1) {
        failed = 5;
    }
    if (converted != -1) {
        failed = 6;
    }
    u += 1;
    if (u != 0) {
        failed = 7;
    }
    return failed;
}

#elif BUSTER_CASE == 3
/* Widths 7, 8, and 9: boundaries, sign, conversions, and wrap. */
typedef _BitInt(7) S7;
typedef _BitInt(8) S8;
typedef _BitInt(9) S9;
typedef unsigned _BitInt(7) U7;
typedef unsigned _BitInt(8) U8;
typedef unsigned _BitInt(9) U9;

int main(void)
{
    int failed = 0;
    S7 s7_min = -64;
    S7 s7_max = 63;
    S8 s8_min = -128;
    S8 s8_max = 127;
    S9 s9_min = -256;
    S9 s9_max = 255;
    U7 u7 = 127;
    U8 u8 = 255;
    U9 u9 = 511;
    S9 widened = s8_min;
    S8 narrowed = (S8)widened;
    U9 unsigned_wide = (U8)255;

    if (s7_min >= 0 || s7_max <= 0) {
        failed = 1;
    }
    if (s8_min >= 0 || s8_max <= 0) {
        failed = 2;
    }
    if (s9_min >= 0 || s9_max <= 0) {
        failed = 3;
    }
    if (s7_min + s7_max != -1) {
        failed = 4;
    }
    if (s8_min + s8_max != -1) {
        failed = 5;
    }
    if (s9_min + s9_max != -1) {
        failed = 6;
    }
    if (widened != -128) {
        failed = 7;
    }
    if (narrowed != -128) {
        failed = 8;
    }
    if (unsigned_wide != 255) {
        failed = 9;
    }
    u7 += 1;
    if (u7 != 0) {
        failed = 10;
    }
    u8 += 1;
    if (u8 != 0) {
        failed = 11;
    }
    u9 += 1;
    if (u9 != 0) {
        failed = 12;
    }
    return failed;
}

#elif BUSTER_CASE == 4
/* Width 17: signed and unsigned range, conversions, and conversion to int. */
typedef _BitInt(17) S17;
typedef unsigned _BitInt(17) U17;

_Static_assert(_Generic(+((S17)0), S17: 1, default: 0), "unary plus keeps S17");
_Static_assert(_Generic(+((U17)0), U17: 1, default: 0), "unary plus keeps U17");

int main(void)
{
    int failed = 0;
    S17 s = 65535;
    S17 s_min = -65536;
    U17 u = 131071;
    int sum_signed = s + 1;
    int sum_unsigned = u + 1;

    if (s != 65535) {
        failed = 1;
    }
    if (s_min != -65536) {
        failed = 2;
    }
    if (!(s_min < 0)) {
        failed = 3;
    }
    if (u != 131071) {
        failed = 4;
    }
    if (sum_signed != 65536) {
        failed = 5;
    }
    if (sum_unsigned != 131072) {
        failed = 6;
    }
    if (s_min + s != -1) {
        failed = 7;
    }
    return failed;
}

#elif BUSTER_CASE == 5
/* Width 31: conversion to int and safe wrap via unsigned operand. */
typedef _BitInt(31) S31;
typedef unsigned _BitInt(31) U31;

_Static_assert(_Generic(+((S31)0), S31: 1, default: 0), "unary plus keeps S31");
_Static_assert(_Generic(+((U31)0), U31: 1, default: 0), "unary plus keeps U31");

int main(void)
{
    int failed = 0;
    S31 s_min = -1073741824;
    S31 s_max = 1073741823;
    U31 u = 2147483647;
    int promoted = u;
    int sum_signed = s_max + 0;

    if (s_min != -1073741824) {
        failed = 1;
    }
    if (s_max != 1073741823) {
        failed = 2;
    }
    if (!(s_min < 0) || !(s_max > 0)) {
        failed = 3;
    }
    if (u != 2147483647) {
        failed = 4;
    }
    if (promoted != 2147483647) {
        failed = 5;
    }
    if (sum_signed != 1073741823) {
        failed = 6;
    }
    u += 1u;
    if (u != 0) {
        failed = 7;
    }
    return failed;
}

#elif BUSTER_CASE == 6
/* Width 32: mixed arithmetic with int and unsigned int, plus 32-bit wrap. */
typedef _BitInt(32) S32;
typedef unsigned _BitInt(32) U32;

_Static_assert(_Generic(+((S32)0), S32: 1, default: 0), "unary plus keeps S32");
_Static_assert(_Generic(+((U32)0), U32: 1, default: 0), "unary plus keeps U32");

int main(void)
{
    int failed = 0;
    S32 s_min = (-2147483647 - 1);
    S32 s_max = 2147483647;
    S32 s_neg = -1;
    S32 s_next = s_min + 1;
    U32 u_max = 4294967295u;
    U32 u_wrap = u_max;

    if (s_min >= 0) {
        failed = 1;
    }
    if (s_max <= 0) {
        failed = 2;
    }
    if (s_neg >= 0) {
        failed = 3;
    }
    if (s_next != -2147483647) {
        failed = 4;
    }
    if (u_max != 4294967295u) {
        failed = 5;
    }
    u_wrap += 1u;
    if (u_wrap != 0) {
        failed = 6;
    }
    if (u_max + 1u != 0) {
        failed = 7;
    }
    return failed;
}

#elif BUSTER_CASE == 7
/* Width 33: values beyond 32 bits, sign, and 33-bit unsigned wrap. */
typedef _BitInt(33) S33;
typedef unsigned _BitInt(33) U33;

_Static_assert(_Generic(+((S33)0), _BitInt(33): 1, long long: 0, default: 0), "_BitInt(33) is not promoted");
_Static_assert(_Generic(+((U33)0), unsigned _BitInt(33): 1, default: 0), "unsigned _BitInt(33) is not promoted");

int main(void)
{
    int failed = 0;
    S33 s_min = -4294967296LL;
    S33 s_max = 4294967295LL;
    S33 s_next = s_min + 1;
    U33 u_max = 8589934591ULL;
    U33 u_mid = 4294967296ULL;
    U33 u_wrap = u_max;

    if (s_min >= 0) {
        failed = 1;
    }
    if (s_max <= 0) {
        failed = 2;
    }
    if (s_next != -4294967295LL) {
        failed = 3;
    }
    if (u_max != 8589934591ULL) {
        failed = 4;
    }
    if (u_mid != 4294967296ULL) {
        failed = 5;
    }
    u_wrap += 1u;
    if (u_wrap != 0) {
        failed = 6;
    }
    if (u_max + 1u != 0) {
        failed = 7;
    }
    return failed;
}

#elif BUSTER_CASE == 8
/* Width 63: range, sign conversion to long long, and 63-bit wrap. */
typedef _BitInt(63) S63;
typedef unsigned _BitInt(63) U63;

_Static_assert(_Generic(+((S63)0), _BitInt(63): 1, default: 0), "_BitInt(63) is not promoted");
_Static_assert(_Generic(+((U63)0), unsigned _BitInt(63): 1, default: 0), "unsigned _BitInt(63) is not promoted");

int main(void)
{
    int failed = 0;
    S63 s_min = -4611686018427387904LL;
    S63 s_max = 4611686018427387903LL;
    long long s_min_ll = s_min;
    U63 u_max = 9223372036854775807ULL;
    U63 u_wrap = u_max;

    if (s_min >= 0) {
        failed = 1;
    }
    if (s_max <= 0) {
        failed = 2;
    }
    if (s_min_ll != -4611686018427387904LL) {
        failed = 3;
    }
    if (u_max != 9223372036854775807ULL) {
        failed = 4;
    }
    u_wrap += 1;
    if (u_wrap != 0) {
        failed = 5;
    }
    if (u_max + 1 != 0) {
        failed = 6;
    }
    return failed;
}

#elif BUSTER_CASE == 9
/* Width 64: range equal to long long, no promotion, and 64-bit wrap. */
typedef _BitInt(64) S64;
typedef unsigned _BitInt(64) U64;

_Static_assert(_Generic(+((S64)0), _BitInt(64): 1, long long: 0, default: 0), "_BitInt(64) is not promoted");
_Static_assert(_Generic(+((U64)0), unsigned _BitInt(64): 1, unsigned long long: 0, default: 0), "unsigned _BitInt(64) is not promoted");

int main(void)
{
    int failed = 0;
    S64 s_min = -9223372036854775807LL - 1LL;
    S64 s_max = 9223372036854775807LL;
    U64 u_max = 18446744073709551615ULL;
    U64 u_wrap = u_max;
    long long check_min = s_min;
    long long check_max = s_max;

    if (s_min >= 0) {
        failed = 1;
    }
    if (s_max <= 0) {
        failed = 2;
    }
    if (check_min != -9223372036854775807LL - 1LL) {
        failed = 3;
    }
    if (check_max != 9223372036854775807LL) {
        failed = 4;
    }
    if (u_max != 18446744073709551615ULL) {
        failed = 5;
    }
    u_wrap += 1;
    if (u_wrap != 0) {
        failed = 6;
    }
    if (u_max + 1 != 0) {
        failed = 7;
    }
    return failed;
}

#elif BUSTER_CASE == 10
/* Width 65: values above 64 bits, signed range, and 65-bit wrap. */
typedef _BitInt(65) S65;
typedef unsigned _BitInt(65) U65;

_Static_assert(_Generic(+((S65)0), _BitInt(65): 1, default: 0), "_BitInt(65) is not promoted");
_Static_assert(_Generic(+((U65)0), unsigned _BitInt(65): 1, default: 0), "unsigned _BitInt(65) is not promoted");

int main(void)
{
    int failed = 0;
    U65 one = 1;
    U65 high = one << 64;
    U65 max_signed_bits = high - 1;
    U65 max_unsigned = high + (high - 1);
    U65 wraps = max_unsigned;
    S65 s_max = max_signed_bits;
    S65 s_min = -s_max - 1;
    S65 zero_sum = s_min + s_max;

    if (high == 0) {
        failed = 1;
    }
    if ((high >> 64) != 1) {
        failed = 2;
    }
    if (max_unsigned <= high) {
        failed = 3;
    }
    if (s_max <= 0) {
        failed = 4;
    }
    if (s_min >= 0) {
        failed = 5;
    }
    if (zero_sum != -1) {
        failed = 6;
    }
    wraps += 1;
    if (wraps != 0) {
        failed = 7;
    }
    return failed;
}

#elif BUSTER_CASE == 11
/* Width 127: high-bit values, signed boundaries, and 127-bit wrap. */
typedef _BitInt(127) S127;
typedef unsigned _BitInt(127) U127;

_Static_assert(_Generic(+((S127)0), _BitInt(127): 1, default: 0), "_BitInt(127) is not promoted");
_Static_assert(_Generic(+((U127)0), unsigned _BitInt(127): 1, default: 0), "unsigned _BitInt(127) is not promoted");

int main(void)
{
    int failed = 0;
    U127 one = 1;
    U127 high = one << 126;
    U127 max_unsigned = high + (high - 1);
    U127 wraps = max_unsigned;
    S127 s_max = high - 1;
    S127 s_min = -s_max - 1;
    S127 zero_sum = s_min + s_max;

    if (high == 0) {
        failed = 1;
    }
    if ((high >> 126) != 1) {
        failed = 2;
    }
    if ((max_unsigned >> 126) != 1) {
        failed = 3;
    }
    if (s_max <= 0) {
        failed = 4;
    }
    if (s_min >= 0) {
        failed = 5;
    }
    if (zero_sum != -1) {
        failed = 6;
    }
    wraps += 1;
    if (wraps != 0) {
        failed = 7;
    }
    return failed;
}

#elif BUSTER_CASE == 12
/* Conversions: sign extension, zero extension, unsigned truncation, and wrap. */
typedef _BitInt(7) S7;
typedef _BitInt(8) S8;
typedef _BitInt(9) S9;
typedef _BitInt(33) S33;
typedef _BitInt(127) S127;
typedef unsigned _BitInt(7) U7;
typedef unsigned _BitInt(8) U8;
typedef unsigned _BitInt(9) U9;
typedef unsigned _BitInt(33) U33;
typedef unsigned _BitInt(65) U65;
typedef unsigned _BitInt(127) U127;

int main(void)
{
    int failed = 0;
    S7 s7 = -64;
    S9 s9 = s7;
    S33 s33 = s9;
    S127 s127 = s33;
    U7 u7 = 127;
    U9 u9 = u7;
    U127 u127 = u9;
    S8 neg8 = -1;
    U8 un8 = neg8;
    U33 un33 = neg8;
    U127 un127 = neg8;
    U7 u7_max = 127;
    S8 s8_from_u = u7_max;
    U9 u9_max = 255;
    S9 s9_from_u = u9_max;
    U33 big = 4294967295ULL;
    U8 truncated = big;
    U65 huge = ((U65)1) << 64;
    U65 huge_minus_one = huge - 1;
    U65 wide = huge + (U65)4294967296ULL + 7;
    U33 trunc_max = huge_minus_one;
    U33 trunc_low = wide;

    if (s9 != -64) {
        failed = 1;
    }
    if (s33 != -64) {
        failed = 2;
    }
    if (s127 != -64) {
        failed = 3;
    }
    if (u9 != 127) {
        failed = 4;
    }
    if (u127 != 127) {
        failed = 5;
    }
    if (un8 != 255) {
        failed = 6;
    }
    if (un33 != 8589934591ULL) {
        failed = 7;
    }
    if ((un127 >> 126) != 1) {
        failed = 8;
    }
    if (un127 + 1 != 0) {
        failed = 9;
    }
    if (s8_from_u != 127) {
        failed = 10;
    }
    if (s9_from_u != 255) {
        failed = 11;
    }
    if (truncated != 255) {
        failed = 12;
    }
    if (trunc_max != 8589934591ULL) {
        failed = 13;
    }
    if (trunc_low != 4294967303ULL) {
        failed = 14;
    }
    return failed;
}

#elif BUSTER_CASE == 13
/* Bit-precise integer literal suffixes: type selection and values. */
_Static_assert(_Generic(1wb, _BitInt(2): 1, default: 0), "1wb has type _BitInt(2)");
_Static_assert(_Generic(63wb, _BitInt(7): 1, default: 0), "63wb has type _BitInt(7)");
_Static_assert(_Generic(127wb, _BitInt(8): 1, default: 0), "127wb has type _BitInt(8)");
_Static_assert(_Generic(128WB, _BitInt(9): 1, default: 0), "128WB has type _BitInt(9)");
_Static_assert(_Generic(65535wb, _BitInt(17): 1, default: 0), "65535wb has type _BitInt(17)");
_Static_assert(_Generic(255uwb, unsigned _BitInt(8): 1, default: 0), "255uwb has type unsigned _BitInt(8)");
_Static_assert(_Generic(256UWB, unsigned _BitInt(9): 1, default: 0), "256UWB has type unsigned _BitInt(9)");
_Static_assert(_Generic(65536Uwb, unsigned _BitInt(17): 1, default: 0), "65536Uwb has type unsigned _BitInt(17)");
_Static_assert(_Generic(4294967295uwb, unsigned _BitInt(32): 1, default: 0), "4294967295uwb has type unsigned _BitInt(32)");
_Static_assert(_Generic(4294967296uwb, unsigned _BitInt(33): 1, default: 0), "4294967296uwb has type unsigned _BitInt(33)");
_Static_assert(_Generic(18446744073709551615uwb, unsigned _BitInt(64): 1, default: 0), "max 64-bit uwb literal");
_Static_assert(_Generic(18446744073709551616uwb, unsigned _BitInt(65): 1, default: 0), "2^64 uwb literal");
_Static_assert(_Generic(18446744073709551615wb, _BitInt(65): 1, default: 0), "max signed 65-bit wb literal");

int main(void)
{
    int failed = 0;
    _BitInt(8) s = 127wb;
    _BitInt(9) s2 = 128WB;
    unsigned _BitInt(8) u = 255uwb;
    unsigned _BitInt(9) u2 = 256UWB;
    unsigned _BitInt(33) u33 = 4294967296uwb;
    unsigned _BitInt(65) u65 = 18446744073709551616uwb;
    _BitInt(65) s65 = 18446744073709551615wb;

    if (s != 127) {
        failed = 1;
    }
    if (s2 != 128) {
        failed = 2;
    }
    if (u != 255) {
        failed = 3;
    }
    if (u2 != 256) {
        failed = 4;
    }
    if (u33 != 4294967296ULL) {
        failed = 5;
    }
    if ((u65 >> 64) != 1) {
        failed = 6;
    }
    if (s65 != 18446744073709551615wb) {
        failed = 7;
    }
    if (127wb + 1 != 128) {
        failed = 8;
    }
    return failed;
}

#elif BUSTER_CASE == 14
/* Compound assignments across narrow and wide operands. */
typedef _BitInt(17) S17;
typedef unsigned _BitInt(8) U8;
typedef unsigned _BitInt(33) U33;
typedef unsigned _BitInt(65) U65;

int main(void)
{
    int failed = 0;
    U8 u8 = 250;
    S17 s17 = 1000;
    U33 u33 = 4294967296ULL;
    U65 u65 = 1;

    u8 += 10;
    if (u8 != 4) {
        failed = 1;
    }
    u8 -= 10;
    if (u8 != 250) {
        failed = 2;
    }
    u8 *= 2;
    if (u8 != 244) {
        failed = 3;
    }
    u8 /= 2;
    if (u8 != 122) {
        failed = 4;
    }
    u8 %= 10;
    if (u8 != 2) {
        failed = 5;
    }
    u8 <<= 7;
    if (u8 != 0) {
        failed = 6;
    }
    u8 = 128;
    u8 >>= 3;
    if (u8 != 16) {
        failed = 7;
    }
    u8 = 15;
    u8 &= 0x0f;
    if (u8 != 15) {
        failed = 8;
    }
    u8 |= 0x80;
    if (u8 != 143) {
        failed = 9;
    }
    u8 ^= 0xff;
    if (u8 != 112) {
        failed = 10;
    }
    s17 += 2000;
    if (s17 != 3000) {
        failed = 11;
    }
    s17 -= 500;
    if (s17 != 2500) {
        failed = 12;
    }
    s17 *= 2;
    if (s17 != 5000) {
        failed = 13;
    }
    s17 /= 5;
    if (s17 != 1000) {
        failed = 14;
    }
    s17 %= 7;
    if (s17 != 6) {
        failed = 15;
    }
    s17 = -1000;
    s17 += 500;
    if (s17 != -500) {
        failed = 16;
    }
    u33 += 1;
    if (u33 != 4294967297ULL) {
        failed = 17;
    }
    u33 <<= 1;
    if (u33 != 2) {
        failed = 18;
    }
    u65 <<= 64;
    if ((u65 >> 64) != 1) {
        failed = 19;
    }
    u65 += 1;
    if ((u65 >> 64) != 1) {
        failed = 20;
    }
    if ((u65 & 1) != 1) {
        failed = 21;
    }
    return failed;
}

#elif BUSTER_CASE == 15
/* Sign preservation, negative comparisons, and signed division semantics. */
typedef _BitInt(2) S2;
typedef _BitInt(7) S7;
typedef _BitInt(9) S9;
typedef _BitInt(33) S33;
typedef _BitInt(64) S64;
typedef _BitInt(127) S127;

_Static_assert(_Generic((S2)-2 + (S2)1, S2: 1, default: 0), "matching operands keep S2");

int main(void)
{
    int failed = 0;
    S2 two = -2;
    S2 one = 1;
    int sum = two + one;
    S7 s7 = -64;
    S9 s9 = s7;
    S33 s33 = -1;
    S64 s64 = s33;
    S127 s127 = -1;
    S9 neg = -256;
    int quotient = neg / 2;
    int remainder = neg % 5;
    S33 neg33 = -4294967295LL;
    S33 positive33 = -neg33;

    if (sum != -1) {
        failed = 1;
    }
    if (s9 >= 0) {
        failed = 2;
    }
    if (s9 != -64) {
        failed = 3;
    }
    if (s64 >= 0) {
        failed = 4;
    }
    if (s64 != -1) {
        failed = 5;
    }
    if (s127 >= 0) {
        failed = 6;
    }
    if (s127 != -1) {
        failed = 7;
    }
    if (quotient != -128) {
        failed = 8;
    }
    if (remainder != -1) {
        failed = 9;
    }
    if (positive33 <= 0) {
        failed = 10;
    }
    if (positive33 != 4294967295LL) {
        failed = 11;
    }
    return failed;
}

#elif BUSTER_CASE == 16
/* Function call with 127-bit bit-precise integer arguments and return value. */
typedef unsigned _BitInt(127) U127;

static U127 add_u127(U127 left, U127 right)
{
    return left + right;
}

int main(void)
{
    int failed = 0;
    U127 one = 1;
    U127 high = one << 126;
    U127 expected = high + (high - 1);
    U127 result = add_u127(high, high - 1);

    if (result != expected) {
        failed = 1;
    }
    if ((result >> 126) != 1) {
        failed = 2;
    }
    if (result + 1 != 0) {
        failed = 3;
    }
    return failed;
}

#else
#error "define BUSTER_CASE to an integer from 1 through 16"
#endif
