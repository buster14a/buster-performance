#include <stdio.h>
#include <string.h>
static void show(const char* what, long double x) { unsigned char b[16]; memset(b, 0, 16); memcpy(b, &x, 10); printf("%s:", what); for (int i = 9; i >= 0; i--) printf("%02x", b[i]); printf("\n"); }
static void showd(const char* what, double x) { unsigned long long u; memcpy(&u, &x, 8); printf("%s:%016llx\n", what, u); }
long double n1 = 0.0L / 0.0L, n2 = (1.0L / 0.0L) - (1.0L / 0.0L), n3 = (1.0L / 0.0L) * 0.0L, n4 = -(0.0L / 0.0L), n5 = 1.0L / 0.0L, n6 = -1.0L / 0.0L, n7 = __builtin_nanl(""), n8 = __builtin_infl(), n9 = (long double)__builtin_nanf(""), n10 = -__builtin_nanl("");
double d1 = 0.0 / 0.0, d2 = (1.0 / 0.0) - (1.0 / 0.0), d3 = -(0.0 / 0.0), d4 = __builtin_nan("");
int main(void)
{
    show("n1", n1); show("n2", n2); show("n3", n3); show("n4", n4); show("n5", n5); show("n6", n6); show("n7", n7); show("n8", n8); show("n9", n9); show("n10", n10);
    showd("d1", d1); showd("d2", d2); showd("d3", d3); showd("d4", d4);
    long double l1 = 0.0L / 0.0L, l2 = __builtin_nanl(""); double e1 = 0.0 / 0.0;
    show("l1", l1); show("l2", l2); showd("e1", e1);
    return 0;
}
