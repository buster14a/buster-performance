#include <stdio.h>
/* Label differences in a static unsigned table. */
int run(int i) { static const unsigned t[] = { 0, &&b - &&a, &&c - &&a }; goto *(&&a + t[i]); a: return 1; b: return 2; c: return 3; }
int main(void) { printf("%d %d %d\n", run(0), run(1), run(2)); }
