#include <stdio.h>
typedef unsigned __int128 u128;
__attribute__((noinline)) static int id(int x) { return x; }
unsigned gm = 5; volatile int vz;
static void p(const char *s, u128 v) { printf("%s %016lx%016lx\n", s, (unsigned long)(v >> 64), (unsigned long)v); }
__attribute__((noinline)) static u128 a1(void) { u128 w = gm; return w + id(3); }            /* an object: fine */
__attribute__((noinline)) static u128 a2(void) { return id(3) + (u128)gm; }                  /* call first: fine */
__attribute__((noinline)) static u128 a3(unsigned x) { return (u128)x + id(3); }             /* a parameter */
__attribute__((noinline)) static u128 a4(void) { return (u128)gm + (vz ? 1 : 3); }           /* a conditional */
__attribute__((noinline)) static u128 a5(void) { return (u128)gm + (vz || gm); }           
__attribute__((noinline)) static u128 a6(long x) { return (__int128)x - id(3); }
__attribute__((noinline)) static u128 a7(long x) { return (__int128)x / id(3); }
__attribute__((noinline)) static u128 a8(int *q) { return (u128)q[1] | id(3); }
int main(void) { int q[2] = { 1, 2 }; p("a1", a1()); p("a2", a2()); p("a3", a3(5)); p("a4", a4()); p("a5", a5()); p("a6", a6(-9)); p("a7", a7(-9)); p("a8", a8(q)); return 0; }
