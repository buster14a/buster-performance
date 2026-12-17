// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Only for comparing the two lnk runs.
#include <time.h>

time_t __wrap_time(time_t* out)
{
    const time_t stamp = 1797513126;
    if (out != NULL)
    {
        *out = stamp;
    }
    return stamp;
}
