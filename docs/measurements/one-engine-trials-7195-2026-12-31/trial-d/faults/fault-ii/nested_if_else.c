
#include <stdio.h>

__attribute__((noinline))
int nested_if_else(int a, int b)
{
    int r = 0;
    if (a)
        if (b)
            r = 1;
        else
            r = 2;
    return r;
}

int main(void)
{
    printf("%d %d %d %d\n",
           nested_if_else(0, 0), nested_if_else(0, 1),
           nested_if_else(1, 0), nested_if_else(1, 1));
    return 0;
}
