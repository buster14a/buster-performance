/* A 64-bit value widened to 128 bits and then spilled (here by the call in the right operand) is spilled as 8 bytes,
   but read back as a 16-byte object: its high half is whatever follows the slot (here the saved rbp). */
#include <stdio.h>
typedef unsigned __int128 u128;
__attribute__((noinline)) static int id(int x) { return x; }
unsigned gm = 5;
long gl = -7;
__attribute__((noinline)) static u128 add(void) { return (u128)gm + id(3); }
__attribute__((noinline)) static u128 shl(void) { return (u128)gm << id(3); }
__attribute__((noinline)) static __int128 mul(void) { return (__int128)gl * id(3); }
__attribute__((noinline)) static int cmp(void) { return (u128)gm < id(9); }
__attribute__((noinline)) static u128 sel(int c) { return (u128)gm << (c ? 1 : 3); }
static void p(const char *s, u128 v) { printf("%s %016lx%016lx\n", s, (unsigned long)(v >> 64), (unsigned long)v); }
int main(void)
{
    p("add", add());
    p("shl", shl());
    p("mul", (u128)mul());
    printf("cmp %d\n", cmp());
    p("sel", sel(0));
    return 0;
}
