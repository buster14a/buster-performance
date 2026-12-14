#include <stdbit.h>
unsigned long count_intersection(const unsigned long *a, const unsigned long *b, unsigned n)
{
    unsigned long total = 0;
    for (unsigned i = 0; i < n; ++i) total += stdc_count_ones_ul(a[i] & b[i]);
    return total;
}
