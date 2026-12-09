/* __typeof__ of an rvalue keeps its operand's qualifiers on the tape path: clang (and the full pipeline) drop them. */
#include <stdio.h>
volatile float vf;
volatile int vi;
const int ci = 1;
int main(void)
{
    static __typeof__(+vf) a;        /* float */
    static __typeof__((0, vi)) b;    /* int */
    static __typeof__(vi++) c;       /* int */
    static __typeof__((volatile int)vi) d; /* int */
    static __typeof__((0, ci)) e;    /* int */
    printf("%d", _Generic(&a, volatile float *: 1, float *: 2));
    printf("%d", _Generic(&b, volatile int *: 1, int *: 2));
    printf("%d", _Generic(&c, volatile int *: 1, int *: 2));
    printf("%d", _Generic(&d, volatile int *: 1, int *: 2));
    printf("%d\n", _Generic(&e, const int *: 1, int *: 2));
    return 0;
}
