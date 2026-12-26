#include <stdio.h>
#include <complex.h>
_Complex long double g = 3.0L - 0.5iL;
_Complex long double add(_Complex long double a, _Complex long double b) { return a + b; }
int main(void) { _Complex long double x = add(g, 1.0L + 2.0iL); printf("%.3Lf %.3Lf | %.3Lf %.3Lf | %zu\n", creall(g), cimagl(g), creall(x), cimagl(x), sizeof g); }
