#include <stdio.h>
void thrower(void);
static void cl(int *p){ printf("cleanup %d\n", *p); fflush(stdout); }
void cframe(void){ int x __attribute__((cleanup(cl))) = 7; thrower(); printf("not reached\n"); }
