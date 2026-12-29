// Positive Linux x86-64 controls for named floating constants.

#if BUSTER_CASE == 1
#define RESULT float
#define VALUE __builtin_nanf("")
#define CHECK(x) ((x) != (x))
#elif BUSTER_CASE == 2
#define RESULT double
#define VALUE __builtin_nan("")
#define CHECK(x) ((x) != (x))
#elif BUSTER_CASE == 3
#define RESULT long double
#define VALUE __builtin_nanl("")
#define CHECK(x) ((x) != (x))
#elif BUSTER_CASE == 4
#define RESULT float
#define VALUE __builtin_inff()
#define CHECK(x) ((x) > (RESULT)0 && (x) == (x) * (RESULT)2)
#elif BUSTER_CASE == 5
#define RESULT double
#define VALUE __builtin_inf()
#define CHECK(x) ((x) > (RESULT)0 && (x) == (x) * (RESULT)2)
#elif BUSTER_CASE == 6
#define RESULT long double
#define VALUE __builtin_infl()
#define CHECK(x) ((x) > (RESULT)0 && (x) == (x) * (RESULT)2)
#elif BUSTER_CASE == 7
#define RESULT float
#define VALUE __builtin_huge_valf()
#define CHECK(x) ((x) > (RESULT)0 && (x) == (x) * (RESULT)2)
#elif BUSTER_CASE == 8
#define RESULT double
#define VALUE __builtin_huge_val()
#define CHECK(x) ((x) > (RESULT)0 && (x) == (x) * (RESULT)2)
#elif BUSTER_CASE == 9
#define RESULT long double
#define VALUE __builtin_huge_vall()
#define CHECK(x) ((x) > (RESULT)0 && (x) == (x) * (RESULT)2)
#elif BUSTER_CASE == 10
#define RESULT float
#define VALUE __builtin_nansf("")
#define CHECK(x) ((x) != (x))
#elif BUSTER_CASE == 11
#define RESULT double
#define VALUE __builtin_nans("")
#define CHECK(x) ((x) != (x))
#elif BUSTER_CASE == 12
#define RESULT long double
#define VALUE __builtin_nansl("")
#define CHECK(x) ((x) != (x))
#else
#error "define BUSTER_CASE from 1 to 12"
#endif

#ifdef BUSTER_STATIC
static volatile RESULT item = VALUE;
#endif

int main(void)
{
#ifndef BUSTER_STATIC
    volatile RESULT item = VALUE;
#endif
    return !(_Generic(VALUE, RESULT: 1, default: 0) && CHECK(item));
}
