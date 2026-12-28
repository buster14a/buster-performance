#include <stdio.h>
typedef int V4 __attribute__((vector_size(16))); typedef unsigned U4 __attribute__((vector_size(16))); typedef short S4 __attribute__((vector_size(8)));
typedef struct { char c; V4 v; S4 s; } R; typedef struct { char at[3]; } B3; typedef struct { _Atomic V4 v; _Atomic B3 b; _Atomic S4 s; V4 plain; } M;
static int calls; static V4 get(int a) { calls++; return (V4){ a, a + 1, a + 2, a + 3 }; }
static void p(const char* n, V4 v) { printf("%s %d %d %d %d calls %d\n", n, v[0], v[1], v[2], v[3], calls); calls = 0; }
int main(void) {
  V4 x = { 1, 2, 3, 4 }; S4 z = { 9, 8, 7, 6 }; B3 b = { { 1, 2, 3 } };
  R r = { 1, x, { z } }, r2 = { .v = { get(5) }, .c = 2 }, r3 = r; p("member", r.v + r2.v + r3.v);
  _Atomic V4 a = x; V4 a1 = a; p("atomic", a1); _Atomic V4 a2 = (V4){ get(3) }; a1 = a2; p("literal", a1); _Atomic S4 as = z; S4 zs = as; printf("%d %d\n", zs[0], zs[3]);
  M m = { x, b, z, { get(7) } }; M m2 = { .plain = { x }, .v = get(9), .b = b }; a1 = m.v; p("in record", a1 + m.plain); a1 = m2.v; p("designated", a1 + m2.plain); B3 bb = m2.b; printf("%d\n", bb.at[2]);
  a = get(1); a1 = a; p("assigned", a1); m.v = (V4){ x + 1 }; a1 = m.v; p("assigned", a1);
}
