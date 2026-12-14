// The driver of exgen.py's functions (always clang's): each function over the inputs; its result, the cells and the
// calls' counter. With an argument, that one function (a wrong one can crash the rest).
#include <stdio.h>
#include <stdlib.h>
extern long g_calls;
extern long (*const ex_functions[])(long, long, long*, double);
extern const long ex_count;
int main(int argc, char** argv)
{
    static const long xs[] = { 0, 1, -1, 5, -9, 100, 0x12345678, -0x7654321 };
    static const long ys[] = { 0, 3, -2, 7, 250, -100, 0x7fffffff, 65536 };
    static const double ds[] = { 0.0, 1.5, -0.75, 3.25, -100.5, 1e6, 0.001, 7.0 };
    const long only = argc > 1 ? atol(argv[1]) : 0;
    for (long f = only != 0 ? only - 1 : 0; f < (only != 0 ? only : ex_count); f += 1)
    {
        for (unsigned k = 0; k < sizeof(xs) / sizeof(xs[0]); k += 1)
        {
            long cells[8] = { 1, -2, 3, -4, 5, 600, -7000, 80000 };
            g_calls = 0;
            const long value = ex_functions[f](xs[k], ys[k], cells, ds[k]);
            printf("%ld #%u: %ld cells %ld %ld %ld %ld %ld %ld %ld %ld calls %ld\n", f + 1, k, value, cells[0], cells[1], cells[2], cells[3], cells[4], cells[5], cells[6], cells[7], g_calls);
        }
    }
    return 0;
}
