#include "range.h"

unsigned count_active(const struct Range *ranges, unsigned count)
{
    unsigned total = 0;
    for (unsigned i = 0; i < count; ++i) {
        total += (_Bool)ranges[i].first;
    }
    return total;
}
