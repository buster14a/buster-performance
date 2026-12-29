/* C17 compile-only controls. Invalid operands in 6..9 must not run. */
typedef long long V __attribute__((vector_size(16)));
#define A __builtin_ia32_psllqi128
#define B __builtin_ia32_psrlqi128
#if BUSTER_CASE == 1
#if !__has_builtin(__builtin_ia32_psllqi128)
#error missing left feature
#endif
int f(void) { return 1; }
#elif BUSTER_CASE == 2
#if !__has_builtin(__builtin_ia32_psrlqi128)
#error missing right feature
#endif
int f(void) { return 1; }
#elif BUSTER_CASE == 3
V x = A(((V){ 1, 2 }), 4);
#elif BUSTER_CASE == 4
V x = B(((V){ 16, -1 }), 4);
#elif BUSTER_CASE == 5
V f(V x, int n) { return A(B(x, n), n); }
#elif BUSTER_CASE == 6
V f(V x, V n) { return A(x, n); }
#elif BUSTER_CASE == 7
V f(V x, V n) { return B(x, n); }
#elif BUSTER_CASE == 8
int f(V x, V n) { return (int)sizeof(A(x, n)); }
#elif BUSTER_CASE == 9
int f(V x, V n) { return (int)sizeof(B(x, n)); }
#else
#error case
#endif
