#include <stdio.h>
#include <stdlib.h>
long run(long x);
int main(int argc, char** argv) { printf("%ld\n", run(argc > 1 ? atol(argv[1]) : 6)); return 0; }
