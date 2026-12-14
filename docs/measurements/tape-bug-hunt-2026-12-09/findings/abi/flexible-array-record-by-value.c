// A struct with a flexible array member passed or returned by value: clang and the full pipeline class it MEMORY
// (clang's X86_64ABIInfo::classify stops at hasFlexibleArrayMember); the tape path classes it by its members
// (registers), as gcc does.
#include <stdio.h>
struct F { unsigned short m0; double fam[]; };
struct G { int m0; char fam[]; };
int f(struct F p); int g(struct G p, int x); struct G h(int x);
#ifdef CALLER
int main(void) { struct F a; a.m0 = 7; struct G b; b.m0 = 9; printf("%d %d %d\n", f(a), g(b, 4), h(5).m0); return 0; }
#endif
#ifdef CALLEE
int f(struct F p) { return p.m0; }
int g(struct G p, int x) { return p.m0 * 10 + x; }
struct G h(int x) { struct G r; r.m0 = x; return r; }
#endif
