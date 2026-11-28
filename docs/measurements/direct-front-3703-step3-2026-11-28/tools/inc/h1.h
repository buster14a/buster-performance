#ifndef H1_H
#define H1_H
typedef int h1_t;
#define H1_VALUE 41
static inline int h1_loop(int n) { int s = 0; for (int i = 0; i < n; i += 1) { s += i; } while (s > 100) { s -= 1; } return s; }
#endif /* H1_H */
