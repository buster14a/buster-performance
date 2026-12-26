#include <stdio.h>
/* A packed bit-field that spans nine bytes. */
struct __attribute__((packed)) L { unsigned char a : 3; long b : 63; unsigned long c : 64; };
struct L g = { 6, -0x123456789abcdefL, 0xfedcba9876543210ul };
int main(void) { struct L l = { 5, -7, 3 }; struct L *p = &g; printf("%zu | %d %ld %lx | %d %ld %lu |", sizeof g, p->a, (long)p->b, (unsigned long)p->c, l.a, (long)l.b, (unsigned long)l.c); for (unsigned i = 0; i < sizeof g; i++) printf(" %02x", ((unsigned char *)&g)[i]); printf("\n"); }
