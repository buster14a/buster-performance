/*
 * SysV AMD64 LP64 calling-convention controls, one case per build.
 *
 * Compile this file twice, once with BUSTER_CALLER defined (main) and once
 * without (the selected callee), defining BUSTER_CASE to 1..8 for exactly one
 * independent case, then link the two objects. Exit status 0 means that case
 * passed; a nonzero exit status is the failing BUSTER_CASE number.
 *
 * Case 1: long double uses x87 precision beyond double, passed and returned.
 * Case 2: long double wrapped in a record, passed and returned.
 * Case 3: 16-byte vector of four floats via vector_size(16), SSE2 only.
 * Case 4: packed record with an unaligned unsigned int, passed and returned.
 * Case 5: mixed SSE+INTEGER record after six integer arguments.
 * Case 6: mixed SSE+INTEGER record after eight SSE arguments.
 * Case 7: variadic long double, double, integer, and mixed record via stdarg.
 * Case 8: _Complex double arguments and result.
 */

#ifndef BUSTER_CASE
#error "define BUSTER_CASE to 1..8"
#endif

#if BUSTER_CASE < 1 || BUSTER_CASE > 8
#error "BUSTER_CASE must be in 1..8"
#endif

#if BUSTER_CASE == 7
#include <stdarg.h>
#endif

#if BUSTER_CASE == 1

long double abi_case1_callee(long double left, long double right);

#elif BUSTER_CASE == 2

typedef struct LongDoubleBox LongDoubleBox;
struct LongDoubleBox {
    long double value;
};

LongDoubleBox abi_case2_callee(LongDoubleBox input);

#elif BUSTER_CASE == 3

typedef float Vec4f __attribute__((vector_size(16)));

Vec4f abi_case3_callee(Vec4f left, Vec4f right);

#elif BUSTER_CASE == 4

typedef struct PackedInt PackedInt;
struct __attribute__((packed)) PackedInt {
    unsigned char tag;
    unsigned int value;
};

PackedInt abi_case4_callee(PackedInt input);

#elif BUSTER_CASE == 5 || BUSTER_CASE == 6

typedef struct MixedRecord MixedRecord;
struct MixedRecord {
    double value;
    long count;
};

#elif BUSTER_CASE == 7

typedef struct VaMixed VaMixed;
struct VaMixed {
    long count;
    double scale;
};

double abi_case7_callee(long base, ...);

#elif BUSTER_CASE == 8

_Complex double abi_case8_callee(_Complex double left, _Complex double right);

#endif

#if BUSTER_CASE == 5

double abi_case5_callee(long a1, long a2, long a3, long a4, long a5, long a6, MixedRecord record, double f1, double f2);

#elif BUSTER_CASE == 6

double abi_case6_callee(double d0, double d1, double d2, double d3, double d4, double d5, double d6, double d7, MixedRecord record, long i1, long i2);

#endif

#ifdef BUSTER_CALLER

int main(void)
{
    int ok = 1;
#if BUSTER_CASE == 1
    long double left = 1.0L;
    long double right = 0x1p-60L;
    long double expected = 1.0L + 0x1p-60L;
    long double got = abi_case1_callee(left, right);
    if (got != expected)
    {
        ok = 0;
    }
    if (got == 1.0L)
    {
        ok = 0;
    }
    if ((double)got != 1.0)
    {
        ok = 0;
    }
#elif BUSTER_CASE == 2
    LongDoubleBox input;
    input.value = 1.0L + 0x1p-61L;
    LongDoubleBox expected;
    expected.value = 1.0L + 0x1p-60L + 0x1p-61L;
    LongDoubleBox got = abi_case2_callee(input);
    if (got.value != expected.value)
    {
        ok = 0;
    }
    if (got.value == 1.0L + 0x1p-60L)
    {
        ok = 0;
    }
    if ((double)got.value != 1.0)
    {
        ok = 0;
    }
    if (sizeof(LongDoubleBox) != 16u)
    {
        ok = 0;
    }
#elif BUSTER_CASE == 3
    Vec4f left = {
        1.0f,
        2.0f,
        3.0f,
        4.0f,
    };
    Vec4f right = {
        0.5f,
        0.25f,
        0.75f,
        1.5f,
    };
    Vec4f got = abi_case3_callee(left, right);
    if (got[0] != 0.5f)
    {
        ok = 0;
    }
    if (got[1] != 1.75f)
    {
        ok = 0;
    }
    if (got[2] != 2.25f)
    {
        ok = 0;
    }
    if (got[3] != 2.5f)
    {
        ok = 0;
    }
    if (sizeof(Vec4f) != 16u)
    {
        ok = 0;
    }
#elif BUSTER_CASE == 4
    PackedInt input;
    input.tag = 0x11u;
    input.value = 0x12345678u;
    PackedInt got = abi_case4_callee(input);
    if (got.tag != 0x12u)
    {
        ok = 0;
    }
    if (got.value != 0x1336597cu)
    {
        ok = 0;
    }
    if (sizeof(PackedInt) != 5u)
    {
        ok = 0;
    }
#elif BUSTER_CASE == 5
    MixedRecord record;
    record.value = 0.5;
    record.count = 7;
    double got = abi_case5_callee(1, 2, 3, 4, 5, 6, record, 0.25, 0.125);
    if (got != 355.0)
    {
        ok = 0;
    }
    if (sizeof(MixedRecord) != 16u)
    {
        ok = 0;
    }
#elif BUSTER_CASE == 6
    MixedRecord record;
    record.value = 0.5;
    record.count = 3;
    double got = abi_case6_callee(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, record, 4, 5);
    if (got != 4204.0)
    {
        ok = 0;
    }
    if (sizeof(MixedRecord) != 16u)
    {
        ok = 0;
    }
#elif BUSTER_CASE == 7
    VaMixed mixed;
    mixed.count = 3;
    mixed.scale = 0.25;
    double got = abi_case7_callee(10, 1.0L + 0x1p-60L, 0.5, 7L, mixed);
    if (got != 126.0)
    {
        ok = 0;
    }
#elif BUSTER_CASE == 8
    _Complex double left;
    __real__ left = 5.0;
    __imag__ left = 2.0;
    _Complex double right;
    __real__ right = 1.5;
    __imag__ right = 4.5;
    _Complex double got = abi_case8_callee(left, right);
    if (__real__ got != 3.5)
    {
        ok = 0;
    }
    if (__imag__ got != -2.5)
    {
        ok = 0;
    }
#endif
    return ok ? 0 : BUSTER_CASE;
}

#else

#if BUSTER_CASE == 1
long double abi_case1_callee(long double left, long double right)
{
    long double result = left + right;
    return result;
}
#elif BUSTER_CASE == 2
LongDoubleBox abi_case2_callee(LongDoubleBox input)
{
    LongDoubleBox result;
    result.value = input.value + 0x1p-60L;
    return result;
}
#elif BUSTER_CASE == 3
Vec4f abi_case3_callee(Vec4f left, Vec4f right)
{
    Vec4f result = left - right;
    return result;
}
#elif BUSTER_CASE == 4
PackedInt abi_case4_callee(PackedInt input)
{
    PackedInt result;
    result.tag = (unsigned char)(input.tag + 1u);
    result.value = input.value + 0x01020304u;
    return result;
}
#elif BUSTER_CASE == 5
double abi_case5_callee(long a1, long a2, long a3, long a4, long a5, long a6, MixedRecord record, double f1, double f2)
{
    double result = (double)(a1 + 2 * a2 + 3 * a3 + 4 * a4 + 5 * a5 + 6 * a6);
    result += record.value * 16.0;
    result += (double)record.count * 32.0;
    result += f1 * 64.0;
    result += f2 * 128.0;
    return result;
}
#elif BUSTER_CASE == 6
double abi_case6_callee(double d0, double d1, double d2, double d3, double d4, double d5, double d6, double d7, MixedRecord record, long i1, long i2)
{
    double result = d0 + 2.0 * d1 + 3.0 * d2 + 4.0 * d3 + 5.0 * d4 + 6.0 * d5 + 7.0 * d6 + 8.0 * d7;
    result += record.value * 64.0;
    result += (double)record.count * 128.0;
    result += (double)i1 * 256.0;
    result += (double)i2 * 512.0;
    return result;
}
#elif BUSTER_CASE == 7
double abi_case7_callee(long base, ...)
{
    va_list ap;
    va_start(ap, base);
    long double ld = va_arg(ap, long double);
    double d = va_arg(ap, double);
    long i = va_arg(ap, long);
    VaMixed mixed = va_arg(ap, VaMixed);
    va_end(ap);
    long double low = (ld - 1.0L) * 0x1p60L;
    double result = (double)base;
    result += (double)low * 2.0;
    result += d * 4.0;
    result += (double)i * 8.0;
    result += (double)mixed.count * 16.0;
    result += mixed.scale * 32.0;
    return result;
}
#elif BUSTER_CASE == 8
_Complex double abi_case8_callee(_Complex double left, _Complex double right)
{
    _Complex double result = left - right;
    return result;
}
#endif

#endif
