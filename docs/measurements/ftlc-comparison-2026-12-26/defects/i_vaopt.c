#include <stdio.h>
#define STR(...) #__VA_ARGS__
#define XSTR(...) STR(__VA_ARGS__)
#define A 9
#define P(x, ...) x ## __VA_OPT__(x)
#define Q(x, ...) __VA_OPT__(x) ## A
int main(void) { puts(XSTR(P(a, 1))); puts(XSTR(Q(A, 1))); puts(XSTR(P(A, 1))); }
