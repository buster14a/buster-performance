/*
 * LP64 (int 32, long/long long 64, short 16).  Names are __builtin_<name>.
 * Compile with -DBUSTER_CASE=N (N=1..21); exit 0 iff all rows pass.
 * Input->result tables:
 *  1 clz u32:  0x00f00000->8, 0x1->31, 0x80000000->0
 *  2 clzl u64: 0x00f0000000000000->8, 0x1->63, 0x8000000000000000->0
 *  3 clzll u64: 0x00f0000000000000->8, 0x1->63, 0x8000000000000000->0
 *  4 ctz u32:  0x00f00000->20, 0x1->0, 0x80000000->31
 *  5 ctzl u64: 0x00f0000000000000->52, 0x1->0, 0x8000000000000000->63
 *  6 ctzll u64: 0x00f0000000000000->52, 0x1->0, 0x8000000000000000->63
 *  7 popcount u32:  0x12345678->13, 0x0->0, 0xffffffff->32
 *  8 popcountl u64: 0x123456789abcdef0->32, 0x0->0, 0xffffffffffffffff->64
 *  9 popcountll u64: 0x123456789abcdef0->32, 0x0->0, 0xffffffffffffffff->64
 * 10 parity u32:  0x12345678->1, 0x0->0, 0xffffffff->0
 * 11 parityl u64: 0x123456789abcdef1->1, 0x0->0, 0xffffffffffffffff->0
 * 12 parityll u64: 0x123456789abcdef1->1, 0x0->0, 0xffffffffffffffff->0
 * 13 ffs i32:     0x00100000->21, 0x0->0, -2147483648->32
 * 14 ffsl i64:    0x0010000000000000->53, 0x0->0, -9223372036854775808->64
 * 15 ffsll i64:   0x0010000000000000->53, 0x0->0, -9223372036854775808->64
 * 16 clrsb i32:   0x00f00000->7, 0x0->31, -1->31
 * 17 clrsbl i64:  0x00f0000000000000->7, 0x0->63, -1->63
 * 18 clrsbll i64: 0x00f0000000000000->7, 0x0->63, -1->63
 * 19 bswap16:     0x1234->0x3412, 0x0->0, 0x00ff->0xff00
 * 20 bswap32:     0x12345678->0x78563412, 0x0->0, 0x80000001->0x01000080
 * 21 bswap64:     0x0123456789abcdef->0xefcdab8967452301, 0x0->0,
 *                 0x8000000000000001->0x0100000000000080
 * BUSTER_FOLD and BUSTER_TYPE isolate the constant and result type checks.
 */
#ifndef BUSTER_CASE
#error "define BUSTER_CASE to 1..21"
#endif
#if BUSTER_CASE < 1 || BUSTER_CASE > 21
#error "BUSTER_CASE must be 1..21"
#endif

typedef unsigned short U16;
typedef unsigned int U32;
typedef unsigned long UL;
typedef unsigned long long ULL;
typedef long SL;
typedef long long SLL;

_Static_assert(sizeof(int) == 4 && sizeof(long) == 8 && sizeof(long long) == 8 &&
               sizeof(unsigned short) == 2 && sizeof(unsigned int) == 4 &&
               sizeof(unsigned long) == 8 && sizeof(unsigned long long) == 8,
               "LP64 integer widths required");

#define P(IN, OUT) { (IN), (OUT) }
#if defined(BUSTER_FOLD)
#define CASE(N, IT, RT, FN, IN, OUT, ...) \
    _Static_assert(FN((IT)(IN)) == (OUT), "fold case " #N);
#elif defined(BUSTER_TYPE)
#define CASE(N, IT, RT, FN, IN, OUT, ...) \
    _Static_assert(_Generic(FN((IT)1), RT: 1, default: 0), "type case " #N);
#else
#define CASE(N, IT, RT, FN, IN, OUT, ...) \
    static int check_##N(void) \
    { \
        static const struct { IT input; RT expected; } table[] = { \
            P(IN, OUT), __VA_ARGS__ }; \
        int status = 0; \
        for (unsigned long i = 0; i < sizeof table / sizeof table[0]; i += 1) \
        { \
            volatile IT input = table[i].input; \
            RT got = FN(input++); \
            if (got != table[i].expected || input != (IT)(table[i].input + 1)) \
            { \
                status = 1; \
                break; \
            } \
        } \
        return status; \
    }

#endif

#define FIXTURE_1 CASE(1, U32, int, __builtin_clz, 0x00f00000, 8, \
    P(0x1, 31), P(0x80000000, 0))
#define FIXTURE_2 CASE(2, UL, int, __builtin_clzl, 0x00f0000000000000, 8, \
    P(0x1, 63), P(0x8000000000000000, 0))
#define FIXTURE_3 CASE(3, ULL, int, __builtin_clzll, 0x00f0000000000000, 8, \
    P(0x1, 63), P(0x8000000000000000, 0))
#define FIXTURE_4 CASE(4, U32, int, __builtin_ctz, 0x00f00000, 20, \
    P(0x1, 0), P(0x80000000, 31))
#define FIXTURE_5 CASE(5, UL, int, __builtin_ctzl, 0x00f0000000000000, 52, \
    P(0x1, 0), P(0x8000000000000000, 63))
#define FIXTURE_6 CASE(6, ULL, int, __builtin_ctzll, 0x00f0000000000000, 52, \
    P(0x1, 0), P(0x8000000000000000, 63))
#define FIXTURE_7 CASE(7, U32, int, __builtin_popcount, 0x12345678, 13, \
    P(0x0, 0), P(0xffffffff, 32))
#define FIXTURE_8 CASE(8, UL, int, __builtin_popcountl, 0x123456789abcdef0, 32, \
    P(0x0, 0), P(0xffffffffffffffff, 64))
#define FIXTURE_9 CASE(9, ULL, int, __builtin_popcountll, 0x123456789abcdef0, 32, \
    P(0x0, 0), P(0xffffffffffffffff, 64))
#define FIXTURE_10 CASE(10, U32, int, __builtin_parity, 0x12345678, 1, \
    P(0x0, 0), P(0xffffffff, 0))
#define FIXTURE_11 CASE(11, UL, int, __builtin_parityl, 0x123456789abcdef1, 1, \
    P(0x0, 0), P(0xffffffffffffffff, 0))
#define FIXTURE_12 CASE(12, ULL, int, __builtin_parityll, 0x123456789abcdef1, 1, \
    P(0x0, 0), P(0xffffffffffffffff, 0))
#define FIXTURE_13 CASE(13, int, int, __builtin_ffs, 0x00100000, 21, \
    P(0x0, 0), P((-2147483647 - 1), 32))
#define FIXTURE_14 CASE(14, SL, int, __builtin_ffsl, 0x0010000000000000L, 53, \
    P(0x0, 0), P((-9223372036854775807L - 1), 64))
#define FIXTURE_15 CASE(15, SLL, int, __builtin_ffsll, 0x0010000000000000LL, 53, \
    P(0x0, 0), P((-9223372036854775807LL - 1), 64))
#define FIXTURE_16 CASE(16, int, int, __builtin_clrsb, 0x00f00000, 7, \
    P(0x0, 31), P(-1, 31))
#define FIXTURE_17 CASE(17, SL, int, __builtin_clrsbl, 0x00f0000000000000L, 7, \
    P(0x0, 63), P(-1, 63))
#define FIXTURE_18 CASE(18, SLL, int, __builtin_clrsbll, 0x00f0000000000000LL, 7, \
    P(0x0, 63), P(-1, 63))
#define FIXTURE_19 CASE(19, U16, U16, __builtin_bswap16, 0x1234, 0x3412, \
    P(0x0, 0x0), P(0x00ff, 0xff00))
#define FIXTURE_20 CASE(20, U32, U32, __builtin_bswap32, 0x12345678, 0x78563412, \
    P(0x0, 0x0), P(0x80000001, 0x01000080))
#define FIXTURE_21 CASE(21, UL, UL, __builtin_bswap64, 0x0123456789abcdef, \
    0xefcdab8967452301, P(0x0, 0x0), \
    P(0x8000000000000001, 0x0100000000000080))

#define FIXTURE_(N) FIXTURE_##N
#define FIXTURE(N) FIXTURE_(N)
FIXTURE(BUSTER_CASE)

#if !defined(BUSTER_FOLD) && !defined(BUSTER_TYPE)
#define CHECK_(N) check_##N
#define CHECK(N) CHECK_(N)
int main(void)
{
    return CHECK(BUSTER_CASE)();
}
#endif
