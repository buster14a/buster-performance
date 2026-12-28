#include <stdio.h>
struct S { int a, b; };
int load(int c, int *ip) { return *(c ? (void *)0 : ip); }
int member(int c, struct S *s) { return (c ? (void *)0 : s)->b; }
int store(int c, int *ip) { *(c ? (void *)0 : ip) = 0x55667788; return *ip; }
int step(int c, int *ip, void *vp) { return (char *)((c ? ip : vp) + 1) - (char *)(c ? ip : vp); }
int row(int c, char *(*r)[5]) { return (char *)((c ? r : (void *)0) + 1) - (char *)(c ? r : (void *)0); }
int g(double x) { return x == 3.0; }
int fnopen(int c) { int (*p)() = g; int (*q)(double) = g; return (c ? p : q)(3); }
int fnopen2(int c) { int (*p)() = g; int (*q)(double) = g; return (c ? q : p)(3); }
int elvis(int *ip) { return (char *)(((void *)0 ?: ip) + 1) - (char *)ip; }
int elvis2(int *ip, void *vp) { return (char *)((vp ?: ip) + 1) - (char *)(vp ?: ip); }
int elvis3(int *ip) { return (char *)((ip ?: (void *)0) + 1) - (char *)ip; }
int comma(int c, int *ip) { return (char *)((c ? (c, (void *)0) : ip) + 1) - (char *)(c ? (c, (void *)0) : ip); }
int samew(int c, long *lp, long long *llp) { return (char *)((c ? lp : llp) + 1) - (char *)(c ? lp : llp); }
int samew2(int c, char **a, const char **b) { return (char *)((c ? a : b) + 1) - (char *)(c ? a : b); }
int main(void)
{
    int v = 0x01020304; struct S s = { 7, 9 }; char *r[2][5];
    printf("%#x\n", load(0, &v));
    printf("%d\n", member(0, &s));
    printf("%#x\n", store(0, &v));
    printf("%d %d\n", step(1, &v, &v), step(0, &v, &v));
    printf("%d %d\n", row(1, r), row(0, r));
    printf("%d %d %d %d\n", fnopen(1), fnopen(0), fnopen2(1), fnopen2(0));
    printf("elvis %d %d %d\n", elvis(&v), elvis2(&v, &v), elvis3(&v));
    printf("comma %d\n", comma(0, &v));
    printf("samew %d %d\n", samew(0, 0, 0), samew2(0, 0, 0));
}
