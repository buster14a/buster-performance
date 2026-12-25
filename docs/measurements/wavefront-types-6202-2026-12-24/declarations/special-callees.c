#include <stdarg.h>
long a1(long x) { return x * 2; } double a2(double x) { return x * 2; } double a3(double x) { return x * 2; } double a4(double x) { return x * 2; } long a5(long x) { return x * 2; }
long double a14(long double x) { return x * 2; } int a16(const char* f, ...) { va_list v; va_start(v, f); int i = va_arg(v, int); double d = va_arg(v, double); long l = va_arg(v, long); va_end(v); return (int)(i + d * 2 + l); }
void* a17(unsigned long x) { return (void*)(x >> 8); } long a25(long x) { return x * 7; } long a26(long x) { return x * 9; } long* a27(long* p, long m) { return p + m; }
static int g(int x) { return x + 1; } int (*a28(long x))(int) { return x == -3 ? g : 0; } long a23(long x) { return x * 5; }
