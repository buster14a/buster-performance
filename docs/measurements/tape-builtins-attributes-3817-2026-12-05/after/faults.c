// faults.c RUNS DIR PROGRAM ARGS...: runs PROGRAM RUNS times in DIR and prints the median and the range of each
// child's minor page faults (getrusage's ru_minflt through wait4) and its status.
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

static int compare(const void* a, const void* b)
{
    const long x = *(const long*)a;
    const long y = *(const long*)b;
    return (x > y) - (x < y);
}

int main(int argc, char** argv)
{
    int result = 1;
    if (argc >= 4)
    {
        const int runs = atoi(argv[1]);
        long* faults = calloc((size_t)runs, sizeof(long));
        int failed = 0;
        for (int i = 0; i < runs; i += 1)
        {
            const pid_t child = fork();
            if (child == 0)
            {
                if (chdir(argv[2]) == 0)
                {
                    execv(argv[3], argv + 3);
                }
                _exit(127);
            }
            int status = 0;
            struct rusage usage;
            wait4(child, &status, 0, &usage);
            failed += !(WIFEXITED(status) && WEXITSTATUS(status) == 0);
            faults[i] = usage.ru_minflt;
        }
        qsort(faults, (size_t)runs, sizeof(long), compare);
        printf("%s: median %ld minor faults (%ld to %ld) over %d runs, %d failed\n", argv[3], faults[runs / 2], faults[0], faults[runs - 1], runs, failed);
        free(faults);
        result = failed != 0;
    }
    return result;
}
