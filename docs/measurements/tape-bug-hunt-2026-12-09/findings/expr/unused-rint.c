#include <math.h>
void f(double c, float d)
{
    rint(c);
    rintf(d);
    __builtin_rint(c);
}
