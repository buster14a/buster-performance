// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/*
 * C23 enumerated types with a fixed underlying type.
 * Select one independent case with -DBUSTER_CASE=1 through 16.
 * Each main returns 0 only when every check for that case succeeds.
 */

#if BUSTER_CASE == 1
enum FixedU8 : unsigned char
{
    FIXED_U8_ZERO = 0,
    FIXED_U8_ONE = 1,
    FIXED_U8_MAX = 255
};

_Static_assert(sizeof(enum FixedU8) == sizeof(unsigned char),
               "FixedU8 must use unsigned char representation");
_Static_assert(_Alignof(enum FixedU8) == _Alignof(unsigned char),
               "FixedU8 must use unsigned char alignment");

int main(void)
{
    int result = 0;
    enum FixedU8 value = FIXED_U8_ONE;

    if (sizeof(value) != sizeof(unsigned char))
    {
        result = 1;
    }
    if (value != FIXED_U8_ONE)
    {
        result = 2;
    }
    value = FIXED_U8_MAX;
    if ((unsigned int)value != 255U)
    {
        result = 3;
    }
    if ((unsigned int)FIXED_U8_ZERO != 0U)
    {
        result = 4;
    }
    return result;
}

#elif BUSTER_CASE == 2
enum FixedSignedChar : signed char
{
    FIXED_SC_NEG = -7,
    FIXED_SC_ZERO = 0,
    FIXED_SC_POS = 7
};

_Static_assert(sizeof(enum FixedSignedChar) == sizeof(signed char),
               "FixedSignedChar must use signed char representation");
_Static_assert(_Alignof(enum FixedSignedChar) == _Alignof(signed char),
               "FixedSignedChar must use signed char alignment");

int main(void)
{
    int result = 0;
    enum FixedSignedChar negative = FIXED_SC_NEG;
    enum FixedSignedChar positive = FIXED_SC_POS;

    if (sizeof(negative) != sizeof(signed char))
    {
        result = 1;
    }
    if ((int)negative != -7)
    {
        result = 2;
    }
    if ((int)positive != 7)
    {
        result = 3;
    }
    if ((int)FIXED_SC_ZERO != 0)
    {
        result = 4;
    }
    return result;
}

#elif BUSTER_CASE == 3
enum ForwardEnum : unsigned short;

static enum ForwardEnum *forward_identity(enum ForwardEnum *value);

enum ForwardEnum : unsigned short
{
    FORWARD_ENUM_LOW = 0,
    FORWARD_ENUM_HIGH = 65535
};

static enum ForwardEnum *forward_identity(enum ForwardEnum *value)
{
    return value;
}

_Static_assert(sizeof(enum ForwardEnum) == sizeof(unsigned short),
               "ForwardEnum must complete as unsigned short");

int main(void)
{
    int result = 0;
    enum ForwardEnum item = FORWARD_ENUM_HIGH;
    enum ForwardEnum *pointed = forward_identity(&item);

    if (pointed != &item)
    {
        result = 1;
    }
    if ((unsigned int)*pointed != 65535U)
    {
        result = 2;
    }
    if ((unsigned int)item != 65535U)
    {
        result = 3;
    }
    return result;
}

#elif BUSTER_CASE == 4
enum MatchEnum : unsigned int;
enum MatchEnum : unsigned int;
enum MatchEnum : unsigned int;

enum MatchEnum : unsigned int
{
    MATCH_ENUM_LOW = 1U,
    MATCH_ENUM_MAX = 4294967295U
};

static enum MatchEnum match_identity(enum MatchEnum value);

static enum MatchEnum match_identity(enum MatchEnum value)
{
    return value;
}

_Static_assert(sizeof(enum MatchEnum) == sizeof(unsigned int),
               "MatchEnum must use unsigned int representation");

int main(void)
{
    int result = 0;
    enum MatchEnum value = MATCH_ENUM_MAX;
    enum MatchEnum returned = match_identity(value);

    if (returned != MATCH_ENUM_MAX)
    {
        result = 1;
    }
    if ((unsigned int)returned != 4294967295U)
    {
        result = 2;
    }
    if ((unsigned int)MATCH_ENUM_LOW != 1U)
    {
        result = 3;
    }
    return result;
}

#elif BUSTER_CASE == 5
enum SignedCharBound : signed char
{
    SIGNED_CHAR_BOUND_MIN = -128,
    SIGNED_CHAR_BOUND_MAX = 127
};

enum ShortBound : short
{
    SHORT_BOUND_MIN = -32768,
    SHORT_BOUND_MAX = 32767
};

enum IntBound : int
{
    INT_BOUND_MIN = -2147483647 - 1,
    INT_BOUND_MAX = 2147483647
};

enum LongBound : long
{
    LONG_BOUND_MIN = -9223372036854775807L - 1,
    LONG_BOUND_MAX = 9223372036854775807L
};

enum LongLongBound : long long
{
    LONG_LONG_BOUND_MIN = -9223372036854775807LL - 1,
    LONG_LONG_BOUND_MAX = 9223372036854775807LL
};

_Static_assert(sizeof(enum SignedCharBound) == sizeof(signed char),
               "SignedCharBound must use signed char representation");
_Static_assert(sizeof(enum ShortBound) == sizeof(short),
               "ShortBound must use short representation");
_Static_assert(sizeof(enum IntBound) == sizeof(int),
               "IntBound must use int representation");
_Static_assert(sizeof(enum LongBound) == sizeof(long),
               "LongBound must use long representation");
_Static_assert(sizeof(enum LongLongBound) == sizeof(long long),
               "LongLongBound must use long long representation");

int main(void)
{
    int result = 0;
    enum SignedCharBound sc_min = SIGNED_CHAR_BOUND_MIN;
    enum SignedCharBound sc_max = SIGNED_CHAR_BOUND_MAX;
    enum ShortBound s_min = SHORT_BOUND_MIN;
    enum ShortBound s_max = SHORT_BOUND_MAX;
    enum IntBound i_min = INT_BOUND_MIN;
    enum IntBound i_max = INT_BOUND_MAX;
    enum LongBound l_min = LONG_BOUND_MIN;
    enum LongBound l_max = LONG_BOUND_MAX;
    enum LongLongBound ll_min = LONG_LONG_BOUND_MIN;
    enum LongLongBound ll_max = LONG_LONG_BOUND_MAX;

    if ((int)sc_min != -128)
    {
        result = 1;
    }
    if ((int)sc_max != 127)
    {
        result = 2;
    }
    if ((int)s_min != -32768)
    {
        result = 3;
    }
    if ((int)s_max != 32767)
    {
        result = 4;
    }
    if ((int)i_min != (-2147483647 - 1))
    {
        result = 5;
    }
    if ((int)i_max != 2147483647)
    {
        result = 6;
    }
    if ((long)l_min != (-9223372036854775807L - 1))
    {
        result = 7;
    }
    if ((long)l_max != 9223372036854775807L)
    {
        result = 8;
    }
    if ((long long)ll_min != (-9223372036854775807LL - 1))
    {
        result = 9;
    }
    if ((long long)ll_max != 9223372036854775807LL)
    {
        result = 10;
    }
    return result;
}

#elif BUSTER_CASE == 6
enum UnsignedCharBound : unsigned char
{
    UNSIGNED_CHAR_BOUND_MIN = 0,
    UNSIGNED_CHAR_BOUND_MAX = 255
};

enum UnsignedShortBound : unsigned short
{
    UNSIGNED_SHORT_BOUND_MIN = 0,
    UNSIGNED_SHORT_BOUND_MAX = 65535
};

enum UnsignedIntBound : unsigned int
{
    UNSIGNED_INT_BOUND_MIN = 0,
    UNSIGNED_INT_BOUND_MAX = 4294967295U
};

enum UnsignedLongBound : unsigned long
{
    UNSIGNED_LONG_BOUND_MIN = 0,
    UNSIGNED_LONG_BOUND_MAX = 18446744073709551615UL
};

enum UnsignedLongLongBound : unsigned long long
{
    UNSIGNED_LONG_LONG_BOUND_MIN = 0,
    UNSIGNED_LONG_LONG_BOUND_MAX = 18446744073709551615ULL
};

_Static_assert(sizeof(enum UnsignedCharBound) == sizeof(unsigned char),
               "UnsignedCharBound must use unsigned char representation");
_Static_assert(sizeof(enum UnsignedShortBound) == sizeof(unsigned short),
               "UnsignedShortBound must use unsigned short representation");
_Static_assert(sizeof(enum UnsignedIntBound) == sizeof(unsigned int),
               "UnsignedIntBound must use unsigned int representation");
_Static_assert(sizeof(enum UnsignedLongBound) == sizeof(unsigned long),
               "UnsignedLongBound must use unsigned long representation");
_Static_assert(sizeof(enum UnsignedLongLongBound) == sizeof(unsigned long long),
               "UnsignedLongLongBound must use unsigned long long representation");

int main(void)
{
    int result = 0;
    enum UnsignedCharBound uc_min = UNSIGNED_CHAR_BOUND_MIN;
    enum UnsignedCharBound uc_max = UNSIGNED_CHAR_BOUND_MAX;
    enum UnsignedShortBound us_min = UNSIGNED_SHORT_BOUND_MIN;
    enum UnsignedShortBound us_max = UNSIGNED_SHORT_BOUND_MAX;
    enum UnsignedIntBound ui_min = UNSIGNED_INT_BOUND_MIN;
    enum UnsignedIntBound ui_max = UNSIGNED_INT_BOUND_MAX;
    enum UnsignedLongBound ul_min = UNSIGNED_LONG_BOUND_MIN;
    enum UnsignedLongBound ul_max = UNSIGNED_LONG_BOUND_MAX;
    enum UnsignedLongLongBound ull_min = UNSIGNED_LONG_LONG_BOUND_MIN;
    enum UnsignedLongLongBound ull_max = UNSIGNED_LONG_LONG_BOUND_MAX;

    if ((unsigned int)uc_min != 0U)
    {
        result = 1;
    }
    if ((unsigned int)uc_max != 255U)
    {
        result = 2;
    }
    if ((unsigned int)us_min != 0U)
    {
        result = 3;
    }
    if ((unsigned int)us_max != 65535U)
    {
        result = 4;
    }
    if ((unsigned int)ui_min != 0U)
    {
        result = 5;
    }
    if ((unsigned int)ui_max != 4294967295U)
    {
        result = 6;
    }
    if ((unsigned long)ul_min != 0UL)
    {
        result = 7;
    }
    if ((unsigned long)ul_max != 18446744073709551615UL)
    {
        result = 8;
    }
    if ((unsigned long long)ull_min != 0ULL)
    {
        result = 9;
    }
    if ((unsigned long long)ull_max != 18446744073709551615ULL)
    {
        result = 10;
    }
    return result;
}

#elif BUSTER_CASE == 7
enum SignedConversion : signed short
{
    SIGNED_CONVERSION_MIN = -32768,
    SIGNED_CONVERSION_NEG = -12345,
    SIGNED_CONVERSION_POS = 23456,
    SIGNED_CONVERSION_MAX = 32767
};

static enum SignedConversion signed_conversion_from_short(signed short value)
{
    return (enum SignedConversion)value;
}

_Static_assert(sizeof(enum SignedConversion) == sizeof(signed short),
               "SignedConversion must use signed short representation");

int main(void)
{
    int result = 0;
    enum SignedConversion value = SIGNED_CONVERSION_NEG;
    enum SignedConversion round_trip;
    enum SignedConversion from_helper;
    signed short narrow;
    int widened;
    int explicit_value;
    signed short minus_two = -2;

    narrow = value;
    round_trip = (enum SignedConversion)narrow;
    from_helper = signed_conversion_from_short(minus_two);
    widened = value;
    explicit_value = (int)value;

    if (narrow != -12345)
    {
        result = 1;
    }
    if ((int)round_trip != -12345)
    {
        result = 2;
    }
    if ((int)from_helper != -2)
    {
        result = 3;
    }
    if (widened != -12345)
    {
        result = 4;
    }
    if (explicit_value != -12345)
    {
        result = 5;
    }
    if ((int)SIGNED_CONVERSION_MIN != -32768)
    {
        result = 6;
    }
    if ((int)SIGNED_CONVERSION_MAX != 32767)
    {
        result = 7;
    }
    value = SIGNED_CONVERSION_POS;
    narrow = value;
    widened = value;
    if (narrow != 23456)
    {
        result = 8;
    }
    if (widened != 23456)
    {
        result = 9;
    }
    return result;
}

#elif BUSTER_CASE == 8
enum UnsignedConversion : unsigned short
{
    UNSIGNED_CONVERSION_ZERO = 0,
    UNSIGNED_CONVERSION_MID = 40000,
    UNSIGNED_CONVERSION_HIGH = 65535
};

static enum UnsignedConversion unsigned_conversion_from_ushort(unsigned short value)
{
    return (enum UnsignedConversion)value;
}

_Static_assert(sizeof(enum UnsignedConversion) == sizeof(unsigned short),
               "UnsignedConversion must use unsigned short representation");

int main(void)
{
    int result = 0;
    enum UnsignedConversion value = UNSIGNED_CONVERSION_HIGH;
    enum UnsignedConversion round_trip;
    enum UnsignedConversion from_helper;
    unsigned short narrow;
    unsigned int widened;
    unsigned long wider;
    unsigned short mid = 40000;

    narrow = value;
    round_trip = (enum UnsignedConversion)narrow;
    from_helper = unsigned_conversion_from_ushort(mid);
    widened = value;
    wider = value;

    if ((unsigned int)narrow != 65535U)
    {
        result = 1;
    }
    if ((unsigned int)round_trip != 65535U)
    {
        result = 2;
    }
    if ((unsigned int)from_helper != 40000U)
    {
        result = 3;
    }
    if (widened != 65535U)
    {
        result = 4;
    }
    if (wider != 65535UL)
    {
        result = 5;
    }
    if ((unsigned int)UNSIGNED_CONVERSION_ZERO != 0U)
    {
        result = 6;
    }
    value = UNSIGNED_CONVERSION_MID;
    narrow = value;
    widened = value;
    wider = value;
    if ((unsigned int)narrow != 40000U)
    {
        result = 7;
    }
    if (widened != 40000U)
    {
        result = 8;
    }
    if (wider != 40000UL)
    {
        result = 9;
    }
    return result;
}

#elif BUSTER_CASE == 9
enum CompatU8 : unsigned char
{
    COMPAT_U8_MAX = 255
};

enum CompatS16 : signed short
{
    COMPAT_S16_NEG = -12
};

enum CompatUL : unsigned long
{
    COMPAT_UL_MAX = 18446744073709551615UL
};

enum CompatInt : int
{
    COMPAT_INT_NEG = -5
};

_Static_assert(sizeof(enum CompatU8) == sizeof(unsigned char),
               "CompatU8 must use unsigned char representation");
_Static_assert(sizeof(enum CompatS16) == sizeof(signed short),
               "CompatS16 must use signed short representation");
_Static_assert(sizeof(enum CompatUL) == sizeof(unsigned long),
               "CompatUL must use unsigned long representation");
_Static_assert(sizeof(enum CompatInt) == sizeof(int),
               "CompatInt must use int representation");

int main(void)
{
    int result = 0;
    enum CompatU8 u8 = COMPAT_U8_MAX;
    enum CompatS16 s16 = COMPAT_S16_NEG;
    enum CompatUL ul = COMPAT_UL_MAX;
    enum CompatInt si = COMPAT_INT_NEG;

    if (!_Generic(u8, unsigned char: 1, default: 0))
    {
        result = 1;
    }
    if (!_Generic(s16, signed short: 1, default: 0))
    {
        result = 2;
    }
    if (!_Generic(ul, unsigned long: 1, default: 0))
    {
        result = 3;
    }
    if (!_Generic(si, int: 1, default: 0))
    {
        result = 4;
    }
    if (_Generic(u8, int: 1, default: 0))
    {
        result = 5;
    }
    if (!_Generic((enum CompatU8)0, unsigned char: 1, default: 0))
    {
        result = 6;
    }
    if (!_Generic((enum CompatS16)0, signed short: 1, default: 0))
    {
        result = 7;
    }
    if ((unsigned int)u8 != 255U)
    {
        result = 8;
    }
    if ((int)s16 != -12)
    {
        result = 9;
    }
    if ((unsigned long)ul != 18446744073709551615UL)
    {
        result = 10;
    }
    if ((int)si != -5)
    {
        result = 11;
    }
    return result;
}

#elif BUSTER_CASE == 10
enum CompatFn : signed short
{
    COMPAT_FN_MIN = -32768,
    COMPAT_FN_NEG = -77,
    COMPAT_FN_MAX = 32767
};

static signed short compat_fn_impl(signed short value)
{
    return value;
}

int main(void)
{
    int result = 0;
    enum CompatFn (*fn)(enum CompatFn) = compat_fn_impl;
    enum CompatFn argument = COMPAT_FN_NEG;
    enum CompatFn returned;

    returned = fn(argument);
    if ((int)returned != -77)
    {
        result = 1;
    }
    if (!_Generic(compat_fn_impl, enum CompatFn (*)(enum CompatFn): 1, default: 0))
    {
        result = 2;
    }
    if (!_Generic(fn, enum CompatFn (*)(enum CompatFn): 1, default: 0))
    {
        result = 3;
    }
    if (!_Generic(fn, signed short (*)(signed short): 1, default: 0))
    {
        result = 4;
    }
    return result;
}

#elif BUSTER_CASE == 11
enum ArrayKind : unsigned short
{
    ARRAY_KIND_ZERO = 0,
    ARRAY_KIND_ONE = 1,
    ARRAY_KIND_MAX = 65535
};

_Static_assert(sizeof(enum ArrayKind) == sizeof(unsigned short),
               "ArrayKind must use unsigned short representation");

int main(void)
{
    int result = 0;
    enum ArrayKind values[3] = {
        ARRAY_KIND_MAX,
        ARRAY_KIND_ZERO,
        ARRAY_KIND_ONE,
    };
    enum ArrayKind designated[3] = {
        [0] = ARRAY_KIND_ONE,
        [2] = ARRAY_KIND_MAX,
    };
    enum ArrayKind *cursor = values;

    if (sizeof(values) != 3 * sizeof(unsigned short))
    {
        result = 1;
    }
    if ((unsigned int)values[0] != 65535U)
    {
        result = 2;
    }
    if (values[1] != ARRAY_KIND_ZERO)
    {
        result = 3;
    }
    if (values[2] != ARRAY_KIND_ONE)
    {
        result = 4;
    }
    if (designated[0] != ARRAY_KIND_ONE)
    {
        result = 5;
    }
    if ((int)designated[1] != 0)
    {
        result = 6;
    }
    if ((unsigned int)designated[2] != 65535U)
    {
        result = 7;
    }
    if (cursor[2] != ARRAY_KIND_ONE)
    {
        result = 8;
    }
    cursor[1] = ARRAY_KIND_MAX;
    if ((unsigned int)values[1] != 65535U)
    {
        result = 9;
    }
    if (!_Generic(values, enum ArrayKind *: 1, default: 0))
    {
        result = 10;
    }
    if (!_Generic(values, unsigned short *: 1, default: 0))
    {
        result = 11;
    }
    return result;
}

#elif BUSTER_CASE == 12
enum : unsigned char
{
    ANON_GLOBAL_ZERO = 0,
    ANON_GLOBAL_MID = 123,
    ANON_GLOBAL_MAX = 255
} anon_global = ANON_GLOBAL_MAX;

int main(void)
{
    int result = 0;
    enum : signed short
    {
        ANON_LOCAL_ZERO = 0,
        ANON_LOCAL_NEG = -1234,
        ANON_LOCAL_MAX = 32767
    } anon_local = ANON_LOCAL_NEG;
    enum : unsigned int
    {
        ANON_WIDE_ZERO = 0,
        ANON_WIDE_MAX = 4294967295U
    } anon_wide = ANON_WIDE_MAX;

    if (sizeof(anon_global) != sizeof(unsigned char))
    {
        result = 1;
    }
    if ((unsigned int)anon_global != 255U)
    {
        result = 2;
    }
    if (!_Generic(anon_global, unsigned char: 1, default: 0))
    {
        result = 3;
    }
    if (sizeof(anon_local) != sizeof(signed short))
    {
        result = 4;
    }
    if ((int)anon_local != -1234)
    {
        result = 5;
    }
    if (!_Generic(anon_local, signed short: 1, default: 0))
    {
        result = 6;
    }
    if (sizeof(anon_wide) != sizeof(unsigned int))
    {
        result = 7;
    }
    if ((unsigned int)anon_wide != 4294967295U)
    {
        result = 8;
    }
    if (!_Generic(anon_wide, unsigned int: 1, default: 0))
    {
        result = 9;
    }
    if ((unsigned int)ANON_GLOBAL_MID != 123U)
    {
        result = 10;
    }
    if ((int)ANON_LOCAL_ZERO != 0)
    {
        result = 11;
    }
    return result;
}

#elif BUSTER_CASE == 13
enum MemberKind : signed short
{
    MEMBER_KIND_NEG = -30000,
    MEMBER_KIND_ZERO = 0,
    MEMBER_KIND_POS = 30000
};

typedef struct MemberRecord MemberRecord;
struct MemberRecord
{
    unsigned char lead;
    enum MemberKind kind;
    unsigned char tail;
};

int main(void)
{
    int result = 0;
    MemberRecord record = {
        .lead = 1,
        .kind = MEMBER_KIND_NEG,
        .tail = 2,
    };
    MemberRecord other = {
        .kind = MEMBER_KIND_POS,
    };
    MemberRecord *pointer = &record;

    if (sizeof(record.kind) != sizeof(signed short))
    {
        result = 1;
    }
    if ((int)record.kind != -30000)
    {
        result = 2;
    }
    if (record.lead != 1)
    {
        result = 3;
    }
    if (record.tail != 2)
    {
        result = 4;
    }
    if (!_Generic(record.kind, signed short: 1, default: 0))
    {
        result = 5;
    }
    if ((int)other.kind != 30000)
    {
        result = 6;
    }
    if (other.lead != 0)
    {
        result = 7;
    }
    if (other.tail != 0)
    {
        result = 8;
    }
    record.kind = MEMBER_KIND_POS;
    if ((int)record.kind != 30000)
    {
        result = 9;
    }
    if ((int)pointer->kind != 30000)
    {
        result = 10;
    }
    pointer->kind = MEMBER_KIND_ZERO;
    if ((int)record.kind != 0)
    {
        result = 11;
    }
    return result;
}

#elif BUSTER_CASE == 14
enum ArgumentKind : signed short
{
    ARGUMENT_KIND_MIN = -32768,
    ARGUMENT_KIND_NEG = -4321,
    ARGUMENT_KIND_POS = 3456,
    ARGUMENT_KIND_MAX = 32767
};

static int argument_value(enum ArgumentKind value)
{
    return (int)value;
}

static int argument_array_value(enum ArgumentKind *values, int index)
{
    return (int)values[index];
}

int main(void)
{
    int result = 0;
    enum ArgumentKind value = ARGUMENT_KIND_NEG;
    enum ArgumentKind values[2] = {
        ARGUMENT_KIND_POS,
        ARGUMENT_KIND_MAX,
    };
    signed short underlying_value = -4321;

    if (argument_value(value) != -4321)
    {
        result = 1;
    }
    if (argument_value(ARGUMENT_KIND_MIN) != -32768)
    {
        result = 2;
    }
    if (argument_value(ARGUMENT_KIND_MAX) != 32767)
    {
        result = 3;
    }
    if (argument_array_value(values, 0) != 3456)
    {
        result = 4;
    }
    if (argument_array_value(values, 1) != 32767)
    {
        result = 5;
    }
    if (argument_value(underlying_value) != -4321)
    {
        result = 6;
    }
    if (!_Generic(&argument_value, int (*)(enum ArgumentKind): 1, default: 0))
    {
        result = 7;
    }
    if (!_Generic(&argument_array_value, int (*)(enum ArgumentKind *, int): 1, default: 0))
    {
        result = 8;
    }
    return result;
}

#elif BUSTER_CASE == 15
enum ReturnKind : unsigned short
{
    RETURN_KIND_ZERO = 0,
    RETURN_KIND_LOW = 17,
    RETURN_KIND_HIGH = 65000,
    RETURN_KIND_MAX = 65535
};

static enum ReturnKind return_low(void)
{
    return RETURN_KIND_LOW;
}

static enum ReturnKind return_high(void)
{
    return RETURN_KIND_HIGH;
}

static enum ReturnKind return_select(int choose_high)
{
    enum ReturnKind result = RETURN_KIND_ZERO;

    if (choose_high)
    {
        result = RETURN_KIND_MAX;
    }
    return result;
}

int main(void)
{
    int result = 0;
    enum ReturnKind low = return_low();
    enum ReturnKind high = return_high();
    enum ReturnKind selected = return_select(1);
    enum ReturnKind unselected = return_select(0);

    if ((unsigned int)low != 17U)
    {
        result = 1;
    }
    if ((unsigned int)high != 65000U)
    {
        result = 2;
    }
    if ((unsigned int)selected != 65535U)
    {
        result = 3;
    }
    if ((unsigned int)unselected != 0U)
    {
        result = 4;
    }
    if (sizeof(return_low()) != sizeof(unsigned short))
    {
        result = 5;
    }
    if (!_Generic(return_low(), enum ReturnKind: 1, default: 0))
    {
        result = 6;
    }
    if (!_Generic(return_low(), unsigned short: 1, default: 0))
    {
        result = 7;
    }
    if (!_Generic(&return_low, enum ReturnKind (*)(void): 1, default: 0))
    {
        result = 8;
    }
    return result;
}

#elif BUSTER_CASE == 16
enum PointerCompat : unsigned short
{
    POINTER_COMPAT_ZERO = 0,
    POINTER_COMPAT_HIGH = 60000,
    POINTER_COMPAT_MAX = 65535
};

_Static_assert(sizeof(enum PointerCompat) == sizeof(unsigned short),
               "PointerCompat must use unsigned short representation");

int main(void)
{
    int result = 0;
    enum PointerCompat value = POINTER_COMPAT_ZERO;
    unsigned short raw = 0;
    unsigned short *underlying_pointer = &value;
    enum PointerCompat *enum_pointer = &raw;

    if (!_Generic(&value, enum PointerCompat *: 1, default: 0))
    {
        result = 1;
    }
    if (!_Generic(&value, unsigned short *: 1, default: 0))
    {
        result = 2;
    }
    if (!_Generic(underlying_pointer, enum PointerCompat *: 1, default: 0))
    {
        result = 3;
    }
    if (!_Generic(enum_pointer, unsigned short *: 1, default: 0))
    {
        result = 4;
    }
    *underlying_pointer = (unsigned short)POINTER_COMPAT_HIGH;
    if (value != POINTER_COMPAT_HIGH)
    {
        result = 5;
    }
    *enum_pointer = POINTER_COMPAT_MAX;
    if ((unsigned int)raw != 65535U)
    {
        result = 6;
    }
    *underlying_pointer = (unsigned short)POINTER_COMPAT_MAX;
    if (value != POINTER_COMPAT_MAX)
    {
        result = 7;
    }
    return result;
}

#else
#error "BUSTER_CASE must be an integer from 1 through 16"
#endif
