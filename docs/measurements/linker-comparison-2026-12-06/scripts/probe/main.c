#include <stdio.h>
#include <stdlib.h>
int helper(int x);
int unused_function(int x) { return x * 3; }
int main(int argc, char** argv)
{
    (void)argv;
    void* p = malloc(16);
    printf("%d\n", helper(argc) + (p != 0));
    free(p);
    return 0;
}
