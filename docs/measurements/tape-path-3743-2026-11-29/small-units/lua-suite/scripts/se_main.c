// The driver of segen.py's functions (always clang's): each function over the inputs, its result, the cells it
// stored to and the calls its bodies made.
#include <stdio.h>
extern long g_count;
extern long (*const se_functions[])(long, long*, double);
extern const char* const se_names[];
extern const long se_count;
#include <stdlib.h>
int main(int argc, char** argv)
{
    // With an argument, that one function (a wrong one can crash the rest).
    const long only = argc > 1 ? atol(argv[1]) : 0;
    static const long inputs[] = { -9, -2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 12 };
    for (long f = only != 0 ? only - 1 : 0; f < (only != 0 ? only : se_count); f += 1)
    {
        for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i += 1)
        {
            long cells[6] = { 1, 2, 3, 4, 5, 6 };
            g_count = 0;
            const long x = inputs[i];
            const long value = se_functions[f](x, cells, (double)x * 0.5 + 0.125);
            printf("%ld (%s) x=%ld: %ld cells %ld %ld %ld %ld %ld %ld calls %ld\n", f + 1, se_names[f], x, value, cells[0], cells[1], cells[2], cells[3], cells[4], cells[5], g_count);
        }
    }
    return 0;
}
