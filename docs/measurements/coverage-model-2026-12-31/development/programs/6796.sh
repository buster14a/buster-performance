# issue: 6796
# on: cc O2
# what: a NaN with < or >= does not raise FE_INVALID
. "$LIB"
cat > a.c <<'E'
#include <fenv.h>
#include <stdio.h>
#pragma STDC FENV_ACCESS ON
__attribute__((noinline)) int lt(double x, double y) { return x < y; }
int main(void)
{
    volatile double z = 0;
    double q = z / z;
    feclearexcept(FE_ALL_EXCEPT);
    lt(q, 1);
    printf("%d\n", fetestexcept(FE_INVALID) != 0);
}
E
same a.c
