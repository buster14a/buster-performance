#ifdef SHIFT
typedef int v4si __attribute__((vector_size(16)));
v4si f(v4si x) { return __builtin_ia32_pslldi128(x, 1); }
#else
int test(volatile double* x) { return __builtin_isgreater(*x, 1.0); }
#endif
