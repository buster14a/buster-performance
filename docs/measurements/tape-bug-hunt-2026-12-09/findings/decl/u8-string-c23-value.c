#include <stdio.h>
int main(void)
{
    int c = u8"\xff"[0];
    printf("%d %d\n", c, _Generic(u8"a", char *: 1, unsigned char *: 2));
    return 0;
}
