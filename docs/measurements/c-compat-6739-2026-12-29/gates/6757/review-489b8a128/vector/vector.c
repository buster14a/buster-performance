// Linux x86-64 direct vector arguments and equal-width explicit casts.
#if BUSTER_CASE == 1
typedef short V __attribute__((vector_size(4)));
typedef int S;
#define F __builtin_clrsb
#define BITS 32
#elif BUSTER_CASE == 2
typedef int V __attribute__((vector_size(8)));
typedef long S;
#define F __builtin_clrsbl
#define BITS 64
#elif BUSTER_CASE == 3
typedef int V __attribute__((vector_size(8)));
typedef long long S;
#define F __builtin_clrsbll
#define BITS 64
#else
#error "define BUSTER_CASE as 1..3"
#endif
typedef int W __attribute__((vector_size(16)));

#if FORM == 1
int f(V v) { return F(v); }
#elif FORM == 2
int f(W w) { return F(w); }
#elif FORM == 3
int f(V v) { return (int)sizeof(F(v)); }
#elif FORM == 4
int answer = F((V){0, 0});
#elif FORM == 5
int f(V v) { return F((S)v); }
int main(void)
{
    volatile V a = {0, 0};
    volatile V b = {-1, -1};
    volatile V c = {1, 0};
    return f(a) != BITS - 1 || f(b) != BITS - 1 || f(c) != BITS - 2;
}
#else
#error "define FORM as 1..5"
#endif
