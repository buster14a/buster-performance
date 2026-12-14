#include "common.h"
long caller(int n)
{
    long target = n * 100 + 7;
    struct ip q = { n, n + 1 };
    struct fp p = { 1.5f * n, 2.5f };
    struct mix m = { n - 3, 0.25 * n };
    struct big b = { n, n * 2, n * 3 };
    TI ti = { .i = n * 3 };
    TS ts = { .s = (short)(-n) };
    TQ tq = { .q = q };
    TF tf = { .p = p };
    TM tm = { .m = m };
    TW tw = { .w = (__int128)n << 70 | 5 };
    TB tb = { .b = b };
    long r = callee(n, n * 3, (short)-n, &target, q, p, m, tw, b);
    r += callee(n, ti, ts, &target, tq, tf, tm, tw, tb) * 3;
    r += callee(n, -5, 70000 - n, &target, q, p, m, (__int128)n * 7, tb) * 5;
    r += vcallee(n, ti, ts, tq, tf, tw, tb) * 7;
    return r;
}
long caller_stacked(int n)
{
    long target = n + 9;
    struct ip q = { n * 2, n * 3 };
    return stacked(1, 2, 3, 4, 5, 6, n, (short)(n - 1), &target, (__int128)n * 9, q, &target);
}
