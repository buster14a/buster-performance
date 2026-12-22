// Four loops of vector operators without a builtin: argv[1] picks one.
#include <stdio.h>
#include <stdlib.h>
typedef unsigned U4 __attribute__((vector_size(16)));
typedef float F4 __attribute__((vector_size(16)));
typedef unsigned char B16 __attribute__((vector_size(16)));
typedef int I8 __attribute__((vector_size(32)));
static unsigned words[4096] __attribute__((aligned(32)));
static float reals[4096] __attribute__((aligned(32)));
static unsigned mix4(int n) { U4 h = { 1, 2, 3, 4 }; const U4* p = (const U4*)words; for (int r = 0; r < n; r++) for (int i = 0; i < 1024; i++) { h = (h ^ p[i]) * 0x9e3779b1u; h ^= h >> 15; } return h[0] ^ h[1] ^ h[2] ^ h[3]; }
static float dot(int n) { F4 s = { 0 }; const F4* p = (const F4*)reals; for (int r = 0; r < n; r++) for (int i = 0; i < 1023; i++) { s += p[i] * p[i + 1]; } return s[0] + s[1] + s[2] + s[3]; }
static unsigned count(int n) { U4 t = { 0 }; const B16* p = (const B16*)words; for (int r = 0; r < n; r++) { B16 c = { 0 }; for (int i = 0; i < 1024; i++) { c -= (B16)(p[i] == (unsigned char)(r + 7)); } t += (U4)c; } return t[0] + t[1] + t[2] + t[3]; }
static int wide2(int n) { I8 s = { 0 }; const I8* p = (const I8*)words; for (int r = 0; r < n; r++) for (int i = 0; i < 512; i++) { s = (s + p[i]) ^ (p[i] & (I8)(p[i] > r)); } return s[0] + s[5]; }
int main(int argc, char** argv) { unsigned x = 1; for (int i = 0; i < 4096; i++) { x = x * 1103515245 + 12345; words[i] = x; reals[i] = (float)(x >> 20) / 4096; } int k = atoi(argv[1]), n = atoi(argv[2]); (void)argc;
  printf("%g\n", k == 0 ? (double)mix4(n) : k == 1 ? (double)dot(n) : k == 2 ? (double)count(n) : (double)wide2(n)); return 0; }
