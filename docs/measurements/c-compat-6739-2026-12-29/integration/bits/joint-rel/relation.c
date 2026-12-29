// Standalone C relation-builtin conformance control for #6742. Compile with
// BUSTER_CASE=1..6 and BUSTER_PRECISION=1..3; exit zero means every check passed.

#if !defined(BUSTER_CASE) || BUSTER_CASE < 1 || BUSTER_CASE > 6
#error "BUSTER_CASE must be 1..6"
#endif
#if !defined(BUSTER_PRECISION) || BUSTER_PRECISION < 1 || BUSTER_PRECISION > 3
#error "BUSTER_PRECISION must be 1..3"
#endif

#if BUSTER_PRECISION == 1
typedef float Real;
#elif BUSTER_PRECISION == 2
typedef double Real;
#else
typedef long double Real;
#endif

#if BUSTER_CASE == 1
#define BUSTER_RELATION(a, b) __builtin_isgreater((a), (b))
#elif BUSTER_CASE == 2
#define BUSTER_RELATION(a, b) __builtin_isgreaterequal((a), (b))
#elif BUSTER_CASE == 3
#define BUSTER_RELATION(a, b) __builtin_isless((a), (b))
#elif BUSTER_CASE == 4
#define BUSTER_RELATION(a, b) __builtin_islessequal((a), (b))
#elif BUSTER_CASE == 5
#define BUSTER_RELATION(a, b) __builtin_islessgreater((a), (b))
#else
#define BUSTER_RELATION(a, b) __builtin_isunordered((a), (b))
#endif

static int expected(Real a, Real b)
{
    int result;
#if BUSTER_CASE == 1
    result = a > b;
#elif BUSTER_CASE == 2
    result = a >= b;
#elif BUSTER_CASE == 3
    result = a < b;
#elif BUSTER_CASE == 4
    result = a <= b;
#elif BUSTER_CASE == 5
    result = (a < b) || (a > b);
#else
    result = (a != a) || (b != b);
#endif
    return result;
}

static int check(Real a_value, Real b_value)
{
    int eval_a = 0;
    int eval_b = 0;
    volatile Real a = a_value;
    volatile Real b = b_value;
    const int expected_result = expected(a_value, b_value);
    const int actual_result = BUSTER_RELATION((eval_a += 1, a), (eval_b += 1, b));
    const int type_ok = _Generic(BUSTER_RELATION(a, b), int: 1, default: 0);
    int status = 0;
    if (eval_a != 1 || eval_b != 1 || actual_result != expected_result || type_ok != 1)
    {
        status = 1;
    }
    return status;
}

int main(void)
{
    union Binary64 { unsigned long long bits; double value; };
    const union Binary64 quiet = { 0x7ff8000000000000ULL };
    const union Binary64 infinity = { 0x7ff0000000000000ULL };
    const Real nan_value = (Real)quiet.value;
    const Real inf_value = (Real)infinity.value;
    const Real pairs[][2] = {
        { (Real)1.0, (Real)2.0 },
        { (Real)3.0, (Real)3.0 },
        { (Real)-0.0, (Real)0.0 },
        { nan_value, (Real)1.0 },
        { inf_value, (Real)1.0 },
        { -inf_value, (Real)1.0 },
        { -inf_value, inf_value },
        { inf_value, inf_value },
        { nan_value, nan_value },
    };
    const unsigned long pair_count = (unsigned long)(sizeof(pairs) / sizeof(pairs[0]));
    int status = 0;
    for (unsigned long i = 0; i < pair_count; i += 1)
    {
        for (int reverse = 0; reverse < 2; reverse += 1)
        {
            const Real a = reverse == 0 ? pairs[i][0] : pairs[i][1];
            const Real b = reverse == 0 ? pairs[i][1] : pairs[i][0];
            if (check(a, b) != 0)
            {
                status = 1;
            }
        }
    }
    return status;
}
