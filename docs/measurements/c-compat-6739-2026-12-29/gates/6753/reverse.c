// Linux LP64. Check each declared result type and account for every bit.
#if BUSTER_CASE == 1
typedef unsigned char Word;
#define REVERSE __builtin_bitreverse8
#define BITS 8
#elif BUSTER_CASE == 2
typedef unsigned short Word;
#define REVERSE __builtin_bitreverse16
#define BITS 16
#elif BUSTER_CASE == 3
typedef unsigned int Word;
#define REVERSE __builtin_bitreverse32
#define BITS 32
#elif BUSTER_CASE == 4
typedef unsigned long Word;
#define REVERSE __builtin_bitreverse64
#define BITS 64
#else
#error "define BUSTER_CASE from 1 through 4"
#endif

#if defined(CHECK_ASSERT)
_Static_assert(REVERSE(1) == (1UL << (BITS - 1)), "reverse one");
#elif defined(CHECK_INIT)
static const Word high = REVERSE(1);
#endif

Word reverse(Word input)
{
    return REVERSE(input);
}

static int check(Word x)
{
    unsigned long result = 0;
    for (unsigned i = 0; i < BITS; ++i)
    {
        result = result * 2 + (((unsigned long)x >> i) & 1);
    }
    volatile Word v = x;
    unsigned count = 0;
    Word got = REVERSE((++count, v));
    int type = _Generic(REVERSE((++count, v)), Word: 1, default: 0);
    return got == result && reverse(v) == result && reverse(got) == x && type && count == 1;
}

int main(void)
{
    int failed = 0;
#if defined(CHECK_INIT)
    failed = high != (1UL << (BITS - 1));
#endif
#if BITS <= 16
    for (unsigned long i = 0; i < (1UL << BITS); ++i)
    {
        failed |= !check((Word)i);
    }
#else
    failed |= !check(0) || !check((Word)-1);
    failed |= !check((Word)0x5555555555555555UL) || !check((Word)0xaaaaaaaaaaaaaaaaUL);
    for (unsigned i = 0; i < BITS; ++i)
    {
        failed |= !check((Word)(1UL << i));
        failed |= !check((Word)~(1UL << i));
    }
#endif
    return failed;
}
