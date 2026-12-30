extern int g;
#ifdef T
#define TT struct S { int z; };
#else
#define TT
#endif
int f(int a) { TT for (int i = 0; i < 9; i++) g += a; return a; }
