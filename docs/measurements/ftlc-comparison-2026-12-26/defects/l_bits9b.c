#include <stdio.h>
struct __attribute__((packed)) N { unsigned long a : 5; long b : 64; };
int main(void) { struct N n = { 9, 0x1122334455667788L }; printf("%zu %lu %lx\n", sizeof n, (unsigned long)n.a, (unsigned long)n.b); n.b = -2; printf("%lu %ld\n", (unsigned long)n.a, (long)n.b); }
