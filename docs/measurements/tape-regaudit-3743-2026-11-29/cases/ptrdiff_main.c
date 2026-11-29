#include <stdio.h>
struct V { int a; int b; int c; };
long f1(long, long, struct V*, struct V**, long);
long f2(long, long, long, long, struct V*, struct V**, long);
long f3(long, long, long, long, long, long, struct V*, struct V**, long);
long f4(long, long, long, long, long, long, struct V*, struct V**, long, long);
long f5(long, long, long, long, long, long, struct V*, struct V**, long, long);
long f6(long, long, long, long, long, long, struct V*, struct V**, long, long);
long f7(long, long, long, long, long, long, struct V*, struct V**, long, long);
long f8(long, long, long, long, long, long, struct V*, struct V**, long, long);
long g1(struct V*, struct V**, long, long);
long g2(struct V*, struct V**, long, long, long);
long g3(struct V*, struct V**, long, long, long);
long g4(struct V*, struct V**, long, long, long);
int main(void)
{
    static struct V arr[100];
    struct V* q[4] = { arr + 3, arr + 17, arr + 40, arr + 71 };
    struct V* p = arr + 90;
    printf("%ld %ld %ld %ld\n", f1(3, 5, p, q, 2), f2(3, 5, 7, 11, p, q, 1), f3(3, 5, 7, 11, 13, 17, p, q, 3), f4(3, 5, 7, 11, 13, 17, p, q, 0, 19));
    printf("%ld %ld %ld %ld\n", f5(3, 5, 7, 11, 13, 17, p, q, 2, 19), f6(3, 5, 7, 11, 13, 17, p, q, 1, 19), f7(3, 5, 7, 11, 13, 17, p, q, 3, 19), f8(3, 5, 7, 11, 13, 17, p, q, 0, 19));
    printf("%ld %ld %ld %ld\n", g1(p, q, 0, 1), g2(p, q, 0, 1, 2), g3(p, q, 0, 1, 3), g4(p, q, 2, 1, 3));
    return 0;
}
