#include <stdio.h>
struct V { int a; int b; int c; };
long h(long u, long v) { return u * 3 - v; }
typedef long (*R)(long, long, long, long, struct V*, struct V**, long, int*);
long r0(long, long, long, long, struct V*, struct V**, long, int*); long r1(long, long, long, long, struct V*, struct V**, long, int*);
long r2(long, long, long, long, struct V*, struct V**, long, int*); long r3(long, long, long, long, struct V*, struct V**, long, int*);
long r4(long, long, long, long, struct V*, struct V**, long, int*); long r5(long, long, long, long, struct V*, struct V**, long, int*);
long r6(long, long, long, long, struct V*, struct V**, long, int*); long r7(long, long, long, long, struct V*, struct V**, long, int*);
int main(void)
{
    static struct V records[100];
    for (int k = 0; k < 100; k += 1) { records[k].a = k * 7 - 300; records[k].b = k * k - 2000; records[k].c = k; }
    struct V* q[4] = { records + 3, records + 17, records + 40, records + 71 };
    int arr[8] = { 5, -9, 1234, -77, 3, 0, 99, -1 };
    R f[8] = { r0, r1, r2, r3, r4, r5, r6, r7 };
    for (int k = 0; k < 8; k += 1) { printf("r%d %ld %ld\n", k, f[k](3, -5, 7, 11, records + 90, q, 3, arr), f[k](-1000003, 77, -13, 2, records + 55, q, 2, arr)); }
    return 0;
}
