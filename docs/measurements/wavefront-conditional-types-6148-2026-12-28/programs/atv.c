typedef _Atomic(int *) AP; typedef struct { int a, b; } S8;
void v1(int c, volatile AP *x, volatile AP *y) { int *a = *(c ? x : y); }
void v2(int c, AP *x, volatile AP *y) { int *a = *(c ? x : y); }
void v3(int c, volatile AP *x) { int *a = *(c ? (void *)0 : x); }
void v4(int c, volatile AP *x) { int *a = *&*x; }
void v5(int c, volatile AP *x, AP *y) { __typeof__(c ? x : y) p = x; int *a = *p; }
void v6(int c, volatile _Atomic S8 *x, _Atomic S8 *y) { S8 a = *(c ? x : y); }
void v7(int c, volatile _Atomic long *x, _Atomic long *y) { long a = *(x ?: y); }
void v8(int c, _Atomic(volatile int *) *x, _Atomic(int *) *y) { int a = *(c ? *x : *y); }
void v9(int c, volatile int *x, _Atomic(int *) *y) { int a = *(c ? x : *y); }
int va(int c, volatile AP *x, volatile AP *y) { int *a = *(c ? x : y), *b = *(c ? x : y); return a == b; }
