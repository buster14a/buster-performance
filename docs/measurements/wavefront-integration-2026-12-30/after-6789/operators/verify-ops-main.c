#include <fenv.h>
#include <math.h>
#include <stdio.h>
#ifdef SHIFT
typedef int v4si __attribute__((vector_size(16)));
v4si f(v4si);
int main(void)
{
    v4si y = f((v4si){ 1, 2, 4, -3 });
    printf("%d %d %d %d\n", y[0], y[1], y[2], y[3]);
    return y[0] != 2 || y[1] != 4 || y[2] != 8 || y[3] != -6;
}
#else
int test(volatile double*);
int main(void)
{
    volatile double value = NAN;
    feclearexcept(FE_ALL_EXCEPT);
    int gt = test(&value);
    int invalid = fetestexcept(FE_INVALID);
    printf("gt %d invalid %d\n", gt, invalid);
    return gt || invalid;
}
#endif
