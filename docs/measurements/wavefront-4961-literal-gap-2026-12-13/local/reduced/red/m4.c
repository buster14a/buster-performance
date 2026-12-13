#include <stdio.h>
#include <string.h>
float c1(void), c2(void), c4(void), c5(void), c6(void), c7(void), c8(void), c9(void), c10(void);
double c3(void);
float c11(int), c12(int), c13(int), c14(int);
static unsigned fb(float f) { unsigned u; memcpy(&u, &f, 4); return u; }
#define P(n, e) do { printf("%s %08x\n", n, fb(e)); fflush(stdout); } while (0)
int main(void) {
  P("c1", c1()); P("c2", c2()); printf("c3 %a\n", c3()); P("c4", c4()); P("c5", c5()); P("c6", c6()); P("c7", c7()); P("c8", c8()); P("c9", c9()); P("c10", c10());
  P("c11a", c11(1)); P("c11b", c11(0)); P("c12a", c12(1)); P("c12b", c12(0)); P("c13a", c13(1)); P("c13b", c13(0)); P("c14a", c14(1)); P("c14b", c14(0));
  return 0;
}
