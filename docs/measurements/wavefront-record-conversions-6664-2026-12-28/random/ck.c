#include <stdio.h>
#include <string.h>
typedef struct { int a, b; } A; typedef struct { const char* s; int* p; int n[3]; } R; typedef int I4 __attribute__((vector_size(16))); typedef float F4 __attribute__((vector_size(16))); typedef _Complex double Z; typedef union { int i; float f; char c[8]; } U;
/* constants read back from objects that literals made */
static const A ca = (A){ 1, 2 }; int x1 = ca.b; const int one = (int){ 7 }; int x2 = one + 1; static const Z cz = (int){ 1.5 }; static const Z cy = (float){ 0.1 }; Z x3 = cz; const U cu = (U){ .f = 1.5f }; float x4 = cu.f; int nn = (int){ (int){ 3 } + 1 };
/* open arrays whose elements name literals: these lie behind the array */
int* o1[] = (int*[]){ (int[]){ 1, 2 }, (int[3]){ 3 }, 0, (int[]){ 4, 5, 6 } }; int g1 = 11;
R o2[] = (R[2]){ { "ab", (int[]){ 1, 2 }, { 7 } }, { "cd", (int[2]){ 3, 4 }, { [2] = 8 } } }; int g2 = 12;
const char* const* o3[] = (const char* const*[]){ (const char* const[]){ "x", "yz" }, (const char* const[3]){ "w" } }; int g3 = 13;
A* o4[] = (A*[3]){ &(A){ 1, 2 }, (A[]){ { 3, 4 }, { 5, 6 } } }; int g4 = 14; int** o5[] = (int**[]){ (int*[]){ (int[]){ 21 }, (int[]){ 22, 23 } }, (int*[2]){ &g4 } }; int g5 = 15;
const char* s1[] = (const char*[]){ "abc", "abc", "de" "f", (char[]){ "local" } }; int g6 = 16; char s2[][4] = (char[][4]){ "ab", { "cd" }, { 'e' } }; I4 v1[] = (I4[]){ { 1 }, (I4)(F4){ 2 } }; 
static U u1[] = (U[]){ { 1 }, { .f = 2 }, { .c = "xy" } }; struct { R r; int t; } n1 = { (R){ "in", (int[]){ 31, 32 }, { 33 } }, 34 }; R n2[3] = { [1] = (R){ "mid", (int[]){ 41 } }, [1].n[1] = 42, [0 ... 0] = (R){ "z" } }; int g7 = 17;
_Thread_local int* t1[] = (int*[]){ (int[]){ 51, 52 }, &g7 }; _Thread_local R t2 = (R){ "tl", (int[]){ 53 }, { 54 } }; int g8 = 18;
#define P printf
int f(void) { const A la = (A){ 3, 4 }; static int k = 5; const int lb = (int){ 9 }; int arr[(int){ 3 }]; static const char* names[] = (const char*[]){ "p", "q" }; static A l1[] = (A[]){ { 1 }, { .b = 2 } }; static struct { int a; char t[]; } fl = { 1, "tail" }; const int lc[] = (const int[]){ 1, 2, 3 }; return la.b + k + lb + (int)sizeof arr + names[1][0] + l1[1].b + fl.t[1] + (int)sizeof lc + lc[2]; }
int main(void) {
  P("%d %d %g %g %g %d\n", x1, x2, __real__ x3, __real__ cy, x4, nn); P("%d %d %d %d %d %zu\n", o1[0][1], o1[1][2], o1[2] == 0, o1[3][2], g1, sizeof o1); P("%s %d %d %s %d %d %d %zu\n", o2[0].s, o2[0].p[1], o2[0].n[0], o2[1].s, o2[1].p[1], o2[1].n[2], g2, sizeof o2);
  P("%s %s %s %d %d %zu\n", o3[0][0], o3[0][1], o3[1][0], o3[1][2] == 0, g3, sizeof o3); P("%d %d %d %d %zu\n", o4[0]->b, o4[1][1].b, o4[2] == 0, g4, sizeof o4); P("%d %d %d %d %d %zu\n", *o5[0][0], o5[0][1][1], *o5[1][0], o5[1][1] == 0, g5, sizeof o5);
  P("%s %s %s %s %d %zu\n", s1[0], s1[1], s1[2], s1[3], g6, sizeof s1); P("%s %s %s %zu\n", s2[0], s2[1], s2[2], sizeof s2); P("%d %d %zu\n", v1[0][0], v1[1][0], sizeof v1); P("%d %g %s %zu\n", u1[0].i, u1[1].f, u1[2].c, sizeof u1);
  P("%s %d %d %d\n", n1.r.s, n1.r.p[1], n1.r.n[0], n1.t); P("%s %s %d %d %d %d\n", n2[0].s, n2[1].s, n2[1].p[0], n2[1].n[1], n2[2].s == 0, g7); P("%d %d %s %d %d %d %zu\n", t1[0][1], *t1[1], t2.s, t2.p[0], t2.n[0], g8, sizeof t1); P("%d\n", f()); }
