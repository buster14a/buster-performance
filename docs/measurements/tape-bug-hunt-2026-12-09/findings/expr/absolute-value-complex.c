#include <complex.h>
#include <math.h>
double f(double x)
{
    return cabs(x);
}
float g(double _Complex z)
{
    return cabsf(z);
}
