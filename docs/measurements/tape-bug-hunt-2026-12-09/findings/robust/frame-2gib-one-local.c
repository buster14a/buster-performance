int printf(const char *, ...);
__attribute__((noinline)) int g(char *a, unsigned long n) { volatile long pad[4] = { 1, 2, 3, 4 }; return a[0] + a[n - 1] + a[n - 2] + (int)pad[3]; }
__attribute__((noinline)) int f(void) { char a[2147483632UL]; a[0] = 1; a[sizeof a - 1] = 2; a[sizeof a - 2] = 3; int r = g(a, sizeof a); return r * 100 + a[sizeof a - 1] * 10 + a[sizeof a - 2]; }
int main(void) { printf("%d\n", f()); return 0; }
