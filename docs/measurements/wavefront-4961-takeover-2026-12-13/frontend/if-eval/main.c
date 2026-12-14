#include <stdio.h>
extern int nv; extern int* all[];
int main(void){ for (int i = 0; i < nv; i++) printf("%d %d\n", i, *all[i]); return 0; }
