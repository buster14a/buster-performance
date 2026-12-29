// Linux x86-64 SSE2, GNU17. No shift expression in the oracle has a count above 31.
typedef int V __attribute__((vector_size(16)));
#define LANES ((V){ -2147483647 - 1, -3, 5, 0x7fffffff })
#if BUSTER_CASE == 1
#define SHIFT __builtin_ia32_pslldi128
#elif BUSTER_CASE == 2
#define SHIFT __builtin_ia32_psrldi128
#elif BUSTER_CASE == 3
#define SHIFT __builtin_ia32_psradi128
#else
#error "define BUSTER_CASE as 1, 2 or 3"
#endif

static unsigned int expected(unsigned int v, unsigned int c)
{
#if BUSTER_CASE == 1
    return c < 32 ? v << c : 0u;
#elif BUSTER_CASE == 2
    return c < 32 ? v >> c : 0u;
#else
    unsigned int high = 0u - (v >> 31);
    if (c >= 32) return high;
    if (c == 0) return v;
    return (v >> c) | (high << (32 - c));
#endif
}

static int check(V actual, unsigned int count)
{
    V input = LANES;
    for (int i = 0; i < 4; ++i) {
        if ((unsigned int)actual[i] != expected((unsigned int)input[i], count)) return i + 1;
    }
    return 0;
}

#if FORM == 1
static int source_calls;
static int count_calls;
static volatile V input = { -2147483647 - 1, -3, 5, 0x7fffffff };
static volatile int operand;
static V source(void) { ++source_calls; return input; }
static int amount(void) { ++count_calls; return operand; }

int main(void)
{
    int counts[] = { -2147483647 - 1, -1, 0, 1, 7, 31, 32, 33, 255, 256, 257, 2147483647 };
    for (int i = 0; i < 12; ++i) {
        operand = counts[i];
        V result = SHIFT(source(), amount());
        if (source_calls != i + 1 || count_calls != i + 1) return 50;
        int code = check(result, (unsigned int)counts[i]);
        if (code != 0) return i * 4 + code;
    }
    return 0;
}
#elif FORM == 2
static volatile V input = { -2147483647 - 1, -3, 5, 0x7fffffff };
#define ITEM(c) SHIFT(input, (c))
#else
#define ITEM(c) SHIFT(LANES, (c))
#endif

#if FORM == 2 || FORM == 3
int main(void)
{
#if FORM == 3
    static const
#endif
    V output[] = {
        ITEM(-2147483647 - 1), ITEM(-1), ITEM(0), ITEM(1), ITEM(7), ITEM(31),
        ITEM(32), ITEM(33), ITEM(255), ITEM(256), ITEM(257), ITEM(2147483647)
    };
    int counts[] = { -2147483647 - 1, -1, 0, 1, 7, 31, 32, 33, 255, 256, 257, 2147483647 };
    for (int i = 0; i < 12; ++i) {
        int code = check(output[i], (unsigned int)counts[i]);
        if (code != 0) return i * 4 + code;
    }
    return 0;
}
#endif
