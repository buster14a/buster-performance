// The other loop in the same function can force the reduction back
// to one lane. The test deliberately gives different answers in the
// two orders of evaluation.
#if FORCE == 1
#define REQUIRE _Gang(8)
#elif FORCE == 2
#define REQUIRE _Strict
#else
#define REQUIRE
#endif

#define SUM \
    _Foreach (int j = 0; j < n; ++j) REQUIRE _Reduce(+ : s) \
    { \
        s += x[j]; \
    }
#if STEP == 1
#define INDEX i
#else
#define INDEX (2 * i)
#endif
#define BYTES \
    _Foreach (int i = 0; i < n; ++i) \
    { \
        out[i] = p[INDEX]; \
    }

float combined(const float* x, unsigned char* out, const unsigned char* p, int n)
{
    float s = 0.0f;
#if FIRST
    BYTES
    SUM
#else
    SUM
    BYTES
#endif
    return s;
}
