#include <stdio.h>
typedef struct { int a; } T;
struct S { T; char c; };
int main(void) { printf("%d\n", (int)sizeof(struct S)); return 0; }
