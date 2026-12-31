# issue: 6581
# on: O2
# what: a discarded floating division still raises FE_INEXACT when FENV_ACCESS is on
. "$LIB"
cat > a.c <<'E'
#include <fenv.h>
#pragma STDC FENV_ACCESS ON
static volatile double a = 1.0, b = 3.0;
int main(void)
{
    feclearexcept(FE_ALL_EXCEPT);
    (void)(a / b);
    return !!fetestexcept(FE_INEXACT);
}
E
EXPECT="status 1" same a.c
