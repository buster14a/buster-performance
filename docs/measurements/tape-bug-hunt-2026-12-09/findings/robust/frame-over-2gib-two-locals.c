int printf(const char *, ...);
__attribute__((noinline)) int g(char *a, char *b) { volatile long pad[4] = { 1, 2, 3, 4 }; return a[0] + b[0] + (int)pad[3]; }
__attribute__((noinline)) int f(void) { char a[1200000000UL]; char b[1200000000UL]; a[0] = 1; b[0] = 2; a[1200000000UL - 1] = 3; b[1200000000UL - 1] = 4; int r = g(a, b); return r * 100 + a[1200000000UL - 1] * 10 + b[1200000000UL - 1]; }
int main(void) { printf("%d\n", f()); return 0; }
