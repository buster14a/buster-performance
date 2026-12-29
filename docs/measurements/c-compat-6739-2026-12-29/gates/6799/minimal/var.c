#if BUSTER_CASE == 1
#define M(x, ...) x, __VA_ARGS__
int a[] = { M(1) };
#elif BUSTER_CASE == 2
#define N(x, args...) x, args
int b[] = { N(1,2) };
#elif BUSTER_CASE == 3
#define M(x, ...) x, __VA_ARGS__
int a[] = { M(1,) };
#else
#error case
#endif
