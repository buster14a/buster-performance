#include "count-one-bits.h"
unsigned long cardinality(const unsigned long *words, unsigned n)
{
    unsigned long total = 0;
    for (unsigned i = 0; i < n; ++i) total += count_one_bits_l(words[i]);
    return total;
}
