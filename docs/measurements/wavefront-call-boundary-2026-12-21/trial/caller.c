#include "boundary.h"

typedef int (*Callback)(int, float);
typedef int (*Chooser)(unsigned char, float);

static int invoke(Callback callback, int tag, double x)
{
    return callback(tag, x);
}

void run_cases(int *values)
{
    volatile int wide = 0x235;
    volatile long wider = 0x34567L;
    volatile unsigned u = 44u;
    volatile int pick = 0;
    volatile int nine = 9;
    volatile double neg = -2.5;
    int (*volatile f)(float) = score;
    int (*volatile g)(double, float, int) = mixed;
    Callback volatile cb = by_callback;
    Chooser volatile table[1] = { choose };

    values[0] = byte_arg(wide);
    values[1] = half_arg(wider);
    values[2] = across(7, wide, 3, wider);
    values[3] = seventh(1, 2, 3, 4, 5, 6, wide);
    values[4] = byte_result(u);
    values[5] = half_result(0x1234u);
    values[6] = branch_result(pick, 0x1b2, 0x2a5);
    values[7] = negative_result(14, 25);
    values[8] = f(1.75f);
    values[9] = g(nine, neg, 7);
    values[10] = invoke(cb, 63, 0.125);
    values[11] = table[pick](wide, 4.5);
}
