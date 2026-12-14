int printf(const char *, ...);
void f(int c, long v) { printf(c ? "%d\n" : "%ld\n", v); }
void g(int c, long v) { printf(c ? "%ld\n" : "%ld %d\n", v); }
