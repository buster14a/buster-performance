#include <stdio.h>
#define TN(x) _Generic((x), char *: "char*", const char *: "cchar*", int *: "int*", const int *: "cint*", default: "other")
int main(void) {
  const char cs[] = "x"; const int ci[2] = { 1, 2 }; static const char scs[] = "y"; const char *p = cs; char m[] = "z";
  printf("%s %s %s %s %s %s\n", TN(cs), TN(ci), TN(scs), TN(p), TN(m), TN(&cs[0]));
  return 0;
}
