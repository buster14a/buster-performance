# issue: 6266
# on: cc
# what: a folded 0.0 / 0.0 initializer is the positive quiet NaN
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
static double s = 0.0 / 0.0;
int main(void) { printf("%f\n", s); return 0; }
E
same a.c
