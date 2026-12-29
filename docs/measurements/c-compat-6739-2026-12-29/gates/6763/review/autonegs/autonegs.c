/* Negative tests. Compile only. */
#if BUSTER_CASE == 1
int f(auto x);
#elif BUSTER_CASE == 2
int f(auto int x);
#elif BUSTER_CASE == 3
static inline int f(auto x) { return 0; }
#elif BUSTER_CASE == 4
int add_fn(int a, int b) { return a + b; }
restrict auto fp = add_fn;
#elif BUSTER_CASE == 5
int f(void) { auto x = sizeof(x); return x; }
#elif BUSTER_CASE == 6
int f(void) { auto x = x; return x; }
#else
#error case
#endif
int main(void) { return 0; }
