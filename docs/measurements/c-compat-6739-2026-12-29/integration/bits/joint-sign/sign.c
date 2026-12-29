// Linux x86-64 LP64. The most significant differing bit determines the answer.
#if BUSTER_CASE == 1
typedef int Word;
#define COUNT __builtin_clrsb
#define BITS 32
#elif BUSTER_CASE == 2
typedef long Word;
#define COUNT __builtin_clrsbl
#define BITS 64
#elif BUSTER_CASE == 3
typedef long long Word;
#define COUNT __builtin_clrsbll
#define BITS 64
#else
#error "define BUSTER_CASE from 1 through 3"
#endif
#ifdef CHECK_ASSERT
_Static_assert(COUNT((Word)-1) == BITS - 1, "negative one");
_Static_assert(COUNT((Word)1) == BITS - 2, "one");
#endif
#ifdef CHECK_INIT
static const int stored[] = { COUNT((Word)-1), COUNT((Word)0), COUNT((Word)1) };
#endif

int count_sign_bits(Word input)
{
    return COUNT(input);
}

static int check(Word x, int expected)
{
    volatile Word v = x;
    unsigned visits = 0;
    int type = _Generic(COUNT((++visits, v)), int: 1, default: 0);
    int got = COUNT((++visits, v));
    return got == expected && count_sign_bits(v) == expected && type && visits == 1;
}

int main(void)
{
    int failed = !check(0, BITS - 1) || !check(-1, BITS - 1);
#ifdef CHECK_INIT
    failed |= stored[0] != BITS - 1 || stored[1] != BITS - 1 || stored[2] != BITS - 2;
#endif
    for (unsigned i = 0; i < BITS - 1; ++i)
    {
        int expected = BITS - 2 - (int)i;
        Word bit = (Word)1 << i;
        Word filled = bit | (bit - 1);
        failed |= !check(bit, expected) || !check(~bit, expected);
        failed |= !check(filled, expected) || !check(~filled, expected);
    }
    return failed;
}
