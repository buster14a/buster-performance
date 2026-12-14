struct S { int a; long b; short c; int m[4]; struct S *n; };
int arr[8];
struct S sarr[4];
long fn(int a, long b) { return arr[a] + (sarr[1].c ? 1 : b); }
long fn1(int a, long b) { return a + (sarr[1].c ? 1 : b); }
long fn2(int a, long b, int *p) { return p[a] + (sarr[1].c ? 1 : b); }
long fn3(int a, long b, int *p) { return *p + (sarr[1].c ? 1 : b); }
long fn4(int a, long b) { return arr[a] + (sarr[1].a ? 1 : b); }
