#include <stdio.h>
#include <stdarg.h>
__attribute__((noinline)) static int id(int x) { return x; }
__attribute__((noinline)) static void show(__int128 a, int b) { printf("%016lx%016lx %d\n", (unsigned long)(a >> 64), (unsigned long)a, b); }
__attribute__((noinline)) static void va(int n, ...) { va_list ap; va_start(ap, n); __int128 a = va_arg(ap, __int128); int b = va_arg(ap, int); va_end(ap); show(a, b); }
__attribute__((noinline)) static void t1(long x) { show(x, id(1)); }
__attribute__((noinline)) static void t2(long x) { show(x, 1); }
__attribute__((noinline)) static void t3(unsigned x) { va(2, (__int128)x, id(1)); }
__attribute__((noinline)) static void t4(long x) { show((__int128)x, id(1)); }
__attribute__((noinline)) static void t5(long x) { __int128 w = x; show(w, id(1)); }
long gx = 5;
__attribute__((noinline)) static void t6(void) { show(gx, id(1)); }
int main(void) { t1(5); t2(5); t3(5); t4(-5); t5(5); t6(); return 0; }
