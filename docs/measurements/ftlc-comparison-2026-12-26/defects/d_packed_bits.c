#include <stdio.h>
#include <string.h>
#pragma pack(push, 1)
struct P { unsigned a : 3; unsigned long long b : 61; unsigned c : 5; unsigned long long d : 40; };
#pragma pack(pop)
struct Q { char a; unsigned long long b : 60; unsigned c : 7; } __attribute__((packed));
int main(void) { struct P p; struct Q q; memset(&p, 0, sizeof p); memset(&q, 0, sizeof q); p.a = 5; p.b = 0x123456789abcdefULL; p.c = 17; p.d = 0xaabbccddeeULL; q.a = 1; q.b = 0xfedcba987654321ULL; q.c = 99;
  printf("%zu %zu:", sizeof p, sizeof q); for (unsigned i = 0; i < sizeof p; i++) printf(" %02x", ((unsigned char *)&p)[i]); printf(" |"); for (unsigned i = 0; i < sizeof q; i++) printf(" %02x", ((unsigned char *)&q)[i]); printf("\n%llx %x %llx %llx %x\n", (unsigned long long)p.b, p.c, (unsigned long long)p.d, (unsigned long long)q.b, q.c); }
