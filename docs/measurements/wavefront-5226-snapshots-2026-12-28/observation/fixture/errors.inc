// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Three possible errors, only two of which are real references. Neither the
// spelling order nor the order of successful speculation is authoritative.
static inline int hidden_error(int x)
{
    return x + private_unreachable;
}
static inline int valid_early(int x)
{
    static int tag;
    return x + ++tag;
}
static inline int left(int x)
{
    return x + missing_left;
}
static inline int right(int x);
static inline int bridge(int x)
{
    int hidden_error = x + 1;
#if MODE == 0
    return hidden_error;
#elif MODE == 1
    return left(hidden_error) + right(x);
#elif MODE == 2
    if (0) return left(x) + right(x);
    return hidden_error;
#elif MODE == 3
    goto missing_label;
#elif MODE == 5
    break;
#else
    return left(hidden_error);
#endif
}
static inline int right(int x)
{
    return x + missing_right;
}
static inline int valid_late(int x)
{
    static int tag;
    return x + ++tag;
}
int exercise(int x)
{
    int y = valid_early(x) + valid_late(x) + bridge(x);
#if MODE == 0
    y += right(x) + left(x);
#elif MODE == 4
    if (0) y += right(x);
#endif
    return y;
}
