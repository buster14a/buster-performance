#include <stdio.h>
int main(void)
{
    int r = 1;
#if 0
#/* never */else
    r = 2;
#endif
    printf("%d\n", r);
    return 0;
}
