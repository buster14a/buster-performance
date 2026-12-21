#include <stdio.h>

int observed(void);

int main(void)
{
    int actual = observed();
    printf("expected 17, observed %d\n", actual);
    return actual != 17;
}
