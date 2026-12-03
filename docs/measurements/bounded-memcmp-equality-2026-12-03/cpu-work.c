#define _GNU_SOURCE
#include <sched.h>
int affinity_equal(const cpu_set_t *a, const cpu_set_t *b)
{
    return CPU_EQUAL_S(16,a,b);
}
