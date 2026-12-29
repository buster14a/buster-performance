// C23 digit separator controls; compile one case with -DBUSTER_CASE=1..16.

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to 1..16"
#endif

#if BUSTER_CASE == 14 || BUSTER_CASE == 16
static int text_equal(const char *a, const char *b)
{
    int i = 0;
    int same = 1;
    while (same && (a[i] != '\0' || b[i] != '\0'))
    {
        if (a[i] != b[i])
        {
            same = 0;
        }
        ++i;
    }
    return same;
}
#endif

#if BUSTER_CASE == 1
// Decimal integer separators, value and int type.
int main(void)
{
    const int ok = (1'234'567 == 1234567) && _Generic((1'234'567), int: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 2
// Octal integer separators, value and int type.
int main(void)
{
    const int ok = (01'234'567 == 342391) && _Generic((01'234'567), int: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 3
// Binary integer separators, value and int type.
int main(void)
{
    const int ok = (0b1010'1010'0101'0101 == 0xAA55) && _Generic((0b1010'1010'0101'0101), int: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 4
// Hex integer separators, value and int type.
int main(void)
{
    const int ok = (0x1A'2B'3C'4D == 439041101) && _Generic((0x1A'2B'3C'4D), int: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 5
// Unsigned suffixes across radices, value and unsigned int type.
int main(void)
{
    const int ok =
        (1'2u == 12u) && _Generic((1'2u), unsigned int: 1, default: 0) &&
        (0X1'fU == 31u) && _Generic((0X1'fU), unsigned int: 1, default: 0) &&
        (01'7u == 15u) && _Generic((01'7u), unsigned int: 1, default: 0) &&
        (0b1'1U == 3u) && _Generic((0b1'1U), unsigned int: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 6
// Long suffixes across radices, value and long type.
int main(void)
{
    const int ok =
        (1'2l == 12L) && _Generic((1'2l), long: 1, default: 0) &&
        (0x1'0L == 16L) && _Generic((0x1'0L), long: 1, default: 0) &&
        (01'7l == 15L) && _Generic((01'7l), long: 1, default: 0) &&
        (0b1'1L == 3L) && _Generic((0b1'1L), long: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 7
// Long long suffixes across radices, value and long long type.
int main(void)
{
    const int ok =
        (1'2ll == 12LL) && _Generic((1'2ll), long long: 1, default: 0) &&
        (0x1'0LL == 16LL) && _Generic((0x1'0LL), long long: 1, default: 0) &&
        (01'7ll == 15LL) && _Generic((01'7ll), long long: 1, default: 0) &&
        (0b1'1LL == 3LL) && _Generic((0b1'1LL), long long: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 8
// Unsigned long and unsigned long long suffix combinations.
int main(void)
{
    const int ok =
        (1'2UL == 12UL) && _Generic((1'2UL), unsigned long: 1, default: 0) &&
        (0x1'0lu == 16UL) && _Generic((0x1'0lu), unsigned long: 1, default: 0) &&
        (01'7ULL == 15ULL) && _Generic((01'7ULL), unsigned long long: 1, default: 0) &&
        (0b1'1LLU == 3ULL) && _Generic((0b1'1LLU), unsigned long long: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 9
// Decimal float separators with exponent digits, value and double type.
int main(void)
{
    const int ok =
        (1'2.5'0e+1'0 == 125000000000.0) &&
        _Generic((1'2.5'0e+1'0), double: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 10
// Decimal float suffixes, signed exponent digits and value/type.
int main(void)
{
    const int ok =
        (9'765'625.0E-1'0f == 0.0009765625f) &&
        _Generic((9'765'625.0E-1'0f), float: 1, default: 0) &&
        (1'0.0e+1'0L == 100000000000.0L) &&
        _Generic((1'0.0e+1'0L), long double: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 11
// Hex float fraction and exponent separators, value and double type.
int main(void)
{
    const int ok =
        (0x1'0.8'0p+1'0 == 16896.0) &&
        _Generic((0x1'0.8'0p+1'0), double: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 12
// Upper-case hex float with negative exponent digits and float suffix.
int main(void)
{
    const int ok =
        (0X2'0.0P-1'0f == 0.03125f) &&
        _Generic((0X2'0.0P-1'0f), float: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 13
// Preprocessing arithmetic across all four radices.
#if (1'000 + 0x1'0 + 0b1'0 + 01'0) != 1'026
#define BUSTER_PP_ARITH 1
#elif (1'000 / 2'0 + 0x1'0 * 0b1'0 + 01'0) != 9'0
#define BUSTER_PP_ARITH 2
#else
#define BUSTER_PP_ARITH 0
#endif

int main(void)
{
    return BUSTER_PP_ARITH;
}
#elif BUSTER_CASE == 14
// Stringizing preserves separator spelling in pp tokens.
#define BUSTER_STRING(x) #x

int main(void)
{
    const int ok =
        text_equal(BUSTER_STRING(1'234'567u), "1'234'567u") &&
        text_equal(BUSTER_STRING(0x1A'2BUL), "0x1A'2BUL") &&
        text_equal(BUSTER_STRING(1'2.5'0e+1'0), "1'2.5'0e+1'0") &&
        text_equal(BUSTER_STRING(0x1'0.8p-1'0f), "0x1'0.8p-1'0f");
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 15
// Macro expansion preserves values and types with separators.
#define BUSTER_NUMBER 1'234'567
#define BUSTER_HEX 0x1'0UL
#define BUSTER_OCT 01'23u
#define BUSTER_BIN 0b1'0'10
#define BUSTER_FLOAT 0x1.8'0p1'0
#define BUSTER_INNER 1'000
#define BUSTER_OUTER BUSTER_INNER
#define BUSTER_ID(x) x

int main(void)
{
    const int ok =
        (BUSTER_NUMBER == 1234567) && _Generic((BUSTER_NUMBER), int: 1, default: 0) &&
        (BUSTER_HEX == 16UL) && _Generic((BUSTER_HEX), unsigned long: 1, default: 0) &&
        (BUSTER_OCT == 83u) && _Generic((BUSTER_OCT), unsigned int: 1, default: 0) &&
        (BUSTER_BIN == 10) && _Generic((BUSTER_BIN), int: 1, default: 0) &&
        (BUSTER_FLOAT == 1536.0) && _Generic((BUSTER_FLOAT), double: 1, default: 0) &&
        (BUSTER_OUTER == 1000) && _Generic((BUSTER_OUTER), int: 1, default: 0) &&
        (BUSTER_ID(2'0) == 20) && _Generic((BUSTER_ID(2'0)), int: 1, default: 0);
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 16
// Stringizing after expansion preserves pp spelling; direct # does not expand.
#define BUSTER_TOKEN 1'234'567u
#define BUSTER_PAIR(a, b) a b
#define BUSTER_TEXT(x) #x
#define BUSTER_EXPAND_TEXT(x) BUSTER_TEXT(x)

int main(void)
{
    const int ok =
        text_equal(BUSTER_TEXT(BUSTER_TOKEN), "BUSTER_TOKEN") &&
        text_equal(BUSTER_EXPAND_TEXT(BUSTER_TOKEN), "1'234'567u") &&
        text_equal(BUSTER_EXPAND_TEXT(BUSTER_PAIR(1'2, 0x3'0)), "1'2 0x3'0");
    return ok ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
