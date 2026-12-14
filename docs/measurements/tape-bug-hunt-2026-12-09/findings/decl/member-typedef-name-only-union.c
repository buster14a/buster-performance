#include <stdio.h>
typedef union { long a; char b; } T; struct S { T; char c; };
int main(void) { printf("%d\n", (int)sizeof(struct S)); return 0; }
