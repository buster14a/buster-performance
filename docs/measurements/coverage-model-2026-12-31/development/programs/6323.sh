# issue: 6323
# on: cc O2
# what: a local declaration reached again zeroes its object before evaluating its initializer
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
typedef struct { int a, b; } P;
int main(void)
{
    int n = 0;
again:;
    P s = { n != 0 ? s.b + 1 : 1, 7 };
    printf("%d ", s.a);
    int v[4] = { n != 0 ? v[3] + 1 : 1, 0, 0, 7 };
    printf("%d\n", v[0]);
    if (++n < 2) { goto again; }
    return 0;
}
E
same a.c
