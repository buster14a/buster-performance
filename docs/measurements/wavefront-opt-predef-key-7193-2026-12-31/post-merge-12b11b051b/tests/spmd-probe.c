#include <stdio.h>
int main(void)
{
#ifdef __SPMD_C__
    const int spmd = __SPMD_C__;
#else
    const int spmd = 0;
#endif
#ifdef __OPTIMIZE__
    const int opt = __OPTIMIZE__;
#else
    const int opt = 0;
#endif
#ifdef __NO_INLINE__
    const int noinl = __NO_INLINE__;
#else
    const int noinl = 0;
#endif
    printf("SPMD_C=%d OPTIMIZE=%d NO_INLINE=%d\n", spmd, opt, noinl);
    return 0;
}
