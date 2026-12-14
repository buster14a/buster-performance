#define f(a, b) a + b
#define Y 1
f(1,
#ifdef Y
  2
#else
  3
#endif
)
f(
#if Y == 1 && defined(Y)
x,
#elif 0
z,
#endif
y)
f(
#ifndef Y
1
#else
2
#endif
, 3)
