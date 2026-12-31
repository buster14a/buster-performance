# issue: 6579
# on: O1 O2 Os
# what: converting 1.0 to unsigned long sets FE_INEXACT under FENV_ACCESS ON
. "$LIB"
cat > a.c <<'E'
#include <fenv.h>
#pragma STDC FENV_ACCESS ON
static volatile double x = 1.0;
int main(void)
{
    feclearexcept(FE_ALL_EXCEPT);
    volatile unsigned long y = (unsigned long)x;
    return y != 1 ? 2 : !!fetestexcept(FE_INEXACT);
}
E
same a.c
