#include <stdio.h>
#include <stdlib.h>
#define L for (int i = 0; i < a; i++) s ^= i * 3 + s;
#define L4 L L L L
#define L8 L4 L4
static __attribute__((noinline)) int f1(int a) { int s = 0; L return s; }
static __attribute__((noinline)) int f4(int a) { int s = 0; L4 return s; }
static __attribute__((noinline)) int f16(int a) { int s = 0; L8 L8 return s; }
static __attribute__((noinline)) int f40(int a) { int s = 0; L8 L8 L8 L8 L8 return s; }
int main(int argc, char** argv)
{
    const int n = argc > 1 ? atoi(argv[1]) : 1;
    int (*f)(int) = n == 1 ? f1 : n == 4 ? f4 : n == 16 ? f16 : f40;
    unsigned s = 0;
    for (int k = 0; k < 4000000 / n; k++) { s += (unsigned)f(20 + (k & 1)); }
    printf("%u\n", s);
    return 0;
}
