#define _GNU_SOURCE
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdint.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static uint64_t nanos(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC_RAW, &t) != 0) _exit(125);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

int main(int argc, char** argv)
{
    if (argc < 2) return 125;
    const uint64_t start = nanos();
    const pid_t child = fork();
    if (child < 0) return 125;
    if (child == 0)
    {
        execv(argv[1], argv + 1);
        _exit(127);
    }
    struct rusage usage;
    int status = 0;
    pid_t answer;
    do { answer = wait4(child, &status, 0, &usage); } while (answer < 0 && errno == EINTR);
    const uint64_t end = nanos();
    if (answer != child || !WIFEXITED(status)) return 125;
    const int64_t user = (int64_t)usage.ru_utime.tv_sec * 1000000 + usage.ru_utime.tv_usec;
    const int64_t system = (int64_t)usage.ru_stime.tv_sec * 1000000 + usage.ru_stime.tv_usec;
    printf("wall_ns=%" PRIu64 " user_us=%" PRId64 " system_us=%" PRId64 " minor=%ld major=%ld voluntary=%ld involuntary=%ld\n", end - start, user, system, usage.ru_minflt, usage.ru_majflt, usage.ru_nvcsw, usage.ru_nivcsw);
    return WEXITSTATUS(status);
}
