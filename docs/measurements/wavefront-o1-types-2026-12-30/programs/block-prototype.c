#include <stdio.h>
int outer(int x)
{
    { const int k = 5; static int s = k; x += s; }
    typedef int F(const int k, int (*a)[__builtin_constant_p(k) ? 1 : 2]);
    return x + _Generic((F*)0, int (*)(int, int (*)[1]): 100, int (*)(int, int (*)[2]): 200);
}
int main(void) { printf("%d\n", outer(1)); return 0; }
