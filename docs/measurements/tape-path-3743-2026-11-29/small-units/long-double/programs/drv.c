#include <stdio.h>
#include <stdlib.h>
long run(long x);
int main(int argc, char** argv) { printf("%ld\n", run(atol(argv[1]))); return 0; }
