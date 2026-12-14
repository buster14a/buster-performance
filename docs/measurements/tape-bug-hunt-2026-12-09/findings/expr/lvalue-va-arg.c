#include <stdarg.h>
struct I;
int *f(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    va_arg(ap, int) = 1;
    int *p = &va_arg(ap, int);
    va_end(ap);
    return p;
}
void g(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    (void)va_arg(ap, struct I);
    va_end(ap);
}
