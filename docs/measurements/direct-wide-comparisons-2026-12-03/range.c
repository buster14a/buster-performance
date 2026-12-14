#include "range.h"

unsigned find_range(const struct Range *ranges, unsigned count, Wide value)
{
    unsigned low = 0;
    unsigned high = count;
    while (low < high) {
        unsigned middle = low + (high - low) / 2;
        if (ranges[middle].first <= value) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    if (low && value <= ranges[low - 1].last) {
        return low;
    }
    return 0;
}
