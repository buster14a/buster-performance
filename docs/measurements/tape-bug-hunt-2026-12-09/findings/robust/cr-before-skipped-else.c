#include <stdio.h>
int main(void)
{
    int r = 1;
#if 0
    r = 3;#else
    r = 2;
#endif
    printf("%d\n", r);
    return 0;
}
