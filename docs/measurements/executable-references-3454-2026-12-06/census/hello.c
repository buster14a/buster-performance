#include <stdio.h>
__thread int t = 3;
int main(void) { t += 1; printf("hello %d\n", t); return 0; }
