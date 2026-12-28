// What a test may ask of buster-ld: a start of a lane's thread that fails, and the number of threads that its lanes have started.
#define _GNU_SOURCE
#include <buster/lane.h>
#include <buster/lane_internal.h>
#include <stdio.h>
#include <stdlib.h>
static __attribute__((constructor)) void hooks_begin(void)
{
    const char* const fail_at = getenv("BUSTER_TEST_LANE_FAIL_AT");
    if (fail_at != 0)
    {
        lane_process.fail_at = (uint32_t)strtoul(fail_at, 0, 10);
    }
}
static __attribute__((destructor)) void hooks_end(void)
{
    const char* const path = getenv("BUSTER_TEST_THREADS");
    FILE* const file = path != 0 ? fopen(path, "w") : 0;
    if (file != 0)
    {
        fprintf(file, "%llu\n", (unsigned long long)__atomic_load_n(&lane_process.threads_created, __ATOMIC_RELAXED));
        fclose(file);
    }
}
