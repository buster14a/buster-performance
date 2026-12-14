#include "row.h"

void merge_runs(struct Row *out, const struct Row *left, unsigned nl, const struct Row *right, unsigned nr)
{
    while (nl && nr) {
        if (left->key <= right->key) {
            *out++ = *left++;
            --nl;
        } else {
            *out++ = *right++;
            --nr;
        }
    }
    while (nl--) *out++ = *left++;
    while (nr--) *out++ = *right++;
}

void gather_rows(struct Row *out, const struct Row *rows, const unsigned *order, unsigned n)
{
    for (unsigned i = 0; i < n; ++i) out[i] = rows[order[i]];
}
