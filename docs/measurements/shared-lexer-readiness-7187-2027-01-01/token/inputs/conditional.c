#define N 3
#if defined(N) && (((N) << 1) == 6)
int present = N;
#else
int absent = 97;
#endif
#undef N
#if !defined N
int later;
#endif
#if 0
int hidden;
#elif (2 * 3 == 6)
int chosen;
#endif
