#include <math.h>
#include <stdlib.h>
#include <stdio.h>
int main(int argc, char **argv) {
  double d = -1.5 * argc; float f = -2.5f * argc; long double l = -3.5L * argc;
  printf("%g %g %Lg %g %g %Lg %d %ld\n", fabs(d), fabsf(f), fabsl(l), copysign(1.0, d), copysignf(1.0f, f), copysignl(1.0L, l), abs(-argc), labs(-argc));
  return 0;
}
