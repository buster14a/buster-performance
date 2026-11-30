#include <stdio.h>
#include <stdlib.h>
long run(long x);
int main(int argc, char** argv) { long x = strtol(argv[1], 0, 10); printf("%ld\n", run(x)); return 0; }
