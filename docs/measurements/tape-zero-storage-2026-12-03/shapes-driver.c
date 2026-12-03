#include <stdio.h>
int check_shapes(unsigned);
int main(void)
{
    for (unsigned i=0; i<65536; ++i) if (check_shapes(i)!=0) return 2;
    puts("65536 storage checks");
    return 0;
}
