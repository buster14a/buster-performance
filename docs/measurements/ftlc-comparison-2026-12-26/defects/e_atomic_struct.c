#include <stdio.h>
typedef struct { unsigned char c[3]; } S3; typedef struct { unsigned char c[5]; } S5;
S3 load3(const _Atomic S3 *p) { return *p; } S5 load5(const _Atomic S5 *p) { return *p; }
int main(void) { _Atomic S3 a = {{1, 2, 3}}; _Atomic S5 b = {{1, 2, 3, 4, 5}}; S3 x = load3(&a); S5 y = load5(&b); printf("%d %d %d | %d %d %d %d %d\n", x.c[0], x.c[1], x.c[2], y.c[0], y.c[1], y.c[2], y.c[3], y.c[4]); }
