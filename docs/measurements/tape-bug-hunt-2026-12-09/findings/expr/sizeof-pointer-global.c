#include <string.h>
extern int *gp;
void f(void)
{
    memset(gp, 0, sizeof(gp));
}
unsigned long g(void)
{
    return sizeof(gp) / sizeof(gp[0]);
}
