// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Intern the names before the one used by the first function.
struct Names { int g0, g1, g2, g3, g4, g5, g6, g7; };
extern int top, data[];
int early(void) { return top + data[0]; }
__attribute__((target("sse2"))) int middle(void) { return top + 1; }
__attribute__((target("avx"))) int later(void) { return top + 2; }
extern int g0, g1, g2, g3, g4, g5, g6, g7;
int data[4];
int end(void) { return g0 + g7 + sizeof data; }
