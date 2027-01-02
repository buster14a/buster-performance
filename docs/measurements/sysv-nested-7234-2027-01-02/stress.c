// Standalone exercise of nested, reordered and shared wide members.
// Caller and callee are different translation units, with only .v active.
typedef int V __attribute__((vector_size(WIDTH)));
typedef int H __attribute__((vector_size(16)));
typedef int Y __attribute__((vector_size(32)));
typedef struct { double d; } __attribute__((aligned(32))) Pad32;
typedef struct { H low; } __attribute__((aligned(WIDTH))) PadHalf;
typedef struct { V element[1]; } Good0;
typedef struct { Pad32 element[1]; } Bad0;
#define WRAP(X, N, M) typedef struct { X##N a[1]; } X##M;
#define MANY(X, A, B, C, D, E, F, G, I, J) \
    WRAP(X, A, B) WRAP(X, B, C) WRAP(X, C, D) WRAP(X, D, E) \
    WRAP(X, E, F) WRAP(X, F, G) WRAP(X, G, I) WRAP(X, I, J)
#define DEPTH(X) \
    MANY(X, 0,1,2,3,4,5,6,7,8) \
    MANY(X, 8,9,10,11,12,13,14,15,16) \
    MANY(X, 16,17,18,19,20,21,22,23,24) \
    MANY(X, 24,25,26,27,28,29,30,31,32) \
    MANY(X, 32,33,34,35,36,37,38,39,40) \
    MANY(X, 40,41,42,43,44,45,46,47,48)
DEPTH(Good)
DEPTH(Bad)
typedef struct { Good48 shared; } ViaGood;
typedef union { Good48 shared; double other; } OtherGood;
typedef union { Good48 first; ViaGood again; OtherGood also; V v; } Diamond;
typedef union { V v; Pad32 tail; } VectorFirst;
typedef union { V v; PadHalf tail[1][1]; } Twice;
typedef union { V v; Bad48 tail; } DeepBad;
typedef union { Bad48 head; V v; } BadFirst;
typedef union { Diamond head; V v; PadHalf tail; } ValidThenInvalid;
typedef union { V v; struct { Y single; } x; } LowerHalf;
typedef union { V v; struct { union { Pad32 inner; V whole; } u; } result; } InvalidGrandchild;
typedef union { V v; struct { union { H h; V whole; } u; } result; } ValidGrandchild;
typedef union { V v; struct { double d; } __attribute__((aligned(16))) s[1]; } Small;
#if WIDTH == 64
typedef union { V v; struct { Y part; } __attribute__((aligned(64))) incomplete; LowerHalf complete; } Mixed;
typedef union { V v; struct { Y part; } __attribute__((aligned(64))) incomplete; } PaddedVector;
#define EXTRA(M) M(Mixed) M(PaddedVector)
#else
#define EXTRA(M)
#endif
#define VALID(M) M(Diamond) M(LowerHalf) M(ValidGrandchild) M(Small)
#define MEMORY(M) M(VectorFirst) M(Twice) M(DeepBad) M(BadFirst) M(ValidThenInvalid) M(InvalidGrandchild) EXTRA(M)
#define DECLARE(T) \
    _Static_assert(sizeof(T) == WIDTH, #T); \
    int accept_##T(double a, T v, double b, long last); \
    T produce_##T(long seed);
VALID(DECLARE)
MEMORY(DECLARE)
static V make(long seed)
{
    V v;
    for (int i = 0; i < WIDTH / 4; ++i)
    {
        v[i] = (int)seed + i * 31;
    }
    return v;
}
static int equal(V v, long seed)
{
    int ok = 1;
    for (int i = 0; i < WIDTH / 4; ++i)
    {
        ok &= v[i] == seed + i * 31;
    }
    return ok;
}
#ifdef CALLEE
#define BODY(T) \
    int accept_##T(double a, T x, double b, long last) \
    { \
        return a == 5.25 && equal(x.v, 73) && b == 7.5 && last == 12345; \
    } \
    T produce_##T(long seed) \
    { \
        T data = { .v = make(seed) }; \
        return data; \
    }
VALID(BODY)
MEMORY(BODY)
#else
extern int puts(const char*);
#define EXERCISE(T) \
    { \
        T arg = { .v = make(73) }; \
        if (!accept_##T(5.25, arg, 7.5, 12345)) \
        { \
            puts("bad argument " #T); \
            bad += 1; \
        } \
        else \
        { \
            T result = produce_##T(1719); \
            if (!equal(result.v, 1719)) \
            { \
                puts("bad result " #T); \
                bad += 1; \
            } \
        } \
    }
int main(void)
{
    int bad = 0;
    VALID(EXERCISE)
    MEMORY(EXERCISE)
    return bad;
}
#endif
