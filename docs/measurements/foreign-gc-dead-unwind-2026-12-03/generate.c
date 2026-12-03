#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    int n = atoi(argv[1]);
    if (n < 1 || n > 65536) return 2;
    for (int i = 0; i < n; ++i)
        printf("unsigned scaler_%d(unsigned x) { return (x + %du) * 17u; }\n", i, i+1);
    return 0;
}
