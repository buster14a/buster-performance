#include <stdio.h>
extern int calls, misaligned;
__attribute__((destructor)) static void say(void) { fprintf(stderr, "calls %d misaligned %d\n", calls, misaligned); }
