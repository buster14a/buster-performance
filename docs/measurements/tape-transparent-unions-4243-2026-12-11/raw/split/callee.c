#include <stdarg.h>
#include "common.h"
long callee(int n, TI ti, TS ts, TP tp, TQ tq, TF tf, TM tm, TW tw, TB tb)
{
    return n + ti.i * 3 + ts.s * 5 + *tp.p * 7 + tq.q.a * 11 + tq.q.b * 13 + (long)(tf.p.x * 17) + (long)(tf.p.y * 19) +
           tm.m.a * 23 + (long)(tm.m.d * 29) + (long)(tw.w >> 3) * 31 + tw.s.b * 37 + tb.b.a * 41 + tb.b.b * 43 + tb.b.c * 47;
}
long vcallee(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    TI ti = va_arg(ap, TI);
    TS ts = va_arg(ap, TS);
    TQ tq = va_arg(ap, TQ);
    TF tf = va_arg(ap, TF);
    TW tw = va_arg(ap, TW);
    TB tb = va_arg(ap, TB);
    va_end(ap);
    return n + ti.i * 3 + ts.s * 5 + tq.q.a * 11 + (long)(tf.p.y * 19) + (long)tw.w * 31 + tb.b.c * 47;
}
long stacked(long a, long b, long c, long d, long e, long f, TI ti, TS ts, TP tp, TW tw, TQ tq, TA ta)
{
    TS copy = ts;
    copy.s += 1;
    return a + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + ti.i * 7 + copy.s * 11 + *tp.p * 13 + (long)tw.w * 17 + tq.q.b * 19 + *ta.q * 23;
}
