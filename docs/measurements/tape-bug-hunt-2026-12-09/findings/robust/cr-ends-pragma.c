#include <stdio.h>
int main(void)
{
    int r = 1;
#pragma unknown_thing    r = 2;
    printf("%d\n", r);
    return 0;
}
