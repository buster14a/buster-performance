#include <stdio.h>
#include "boundary.h"

int main(void)
{
    const int expected[12] = { 53, 17767, 17883, 74, 71, 0x3016, 165, 65525, 31, 41, 47, 19 };
    const char *names[12] = {
        "byte argument", "short argument", "mixed widths", "seventh integer argument",
        "computed byte return", "computed short return", "conditional return", "negative to unsigned",
        "indirect float", "mixed register classes", "callback parameter", "table dispatch"
    };
    int actual[12] = { 0 };
    int bad = 0;

    run_cases(actual);
    for (int i = 0; i < 12; i += 1)
    {
        if (actual[i] != expected[i])
        {
            printf("  case %02d  %s  expected %d  got %d\n", i + 1, names[i], expected[i], actual[i]);
            bad += 1;
        }
    }
    printf("  %d/12 correct\n", 12 - bad);
    return bad != 0;
}
