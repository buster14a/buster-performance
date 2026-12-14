// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Direct capability witness for the issue #2546 staging population experiment.
#define _GNU_SOURCE
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/resource.h>

static void report_usage(const char* stage, const struct rusage* usage)
{
    printf("%s\tminflt=%ld\tmajflt=%ld\tmaxrss_kib=%ld\n", stage, usage->ru_minflt, usage->ru_majflt, usage->ru_maxrss);
}

int main(int argc, char** argv)
{
    const bool advise = argc == 1;
    const bool arguments = advise || (argc == 2 && strcmp(argv[1], "--skip-advice") == 0);
    int result = 1;
    if (!arguments)
    {
        fputs("usage: populate-probe [--skip-advice]\n", stderr);
        result = 2;
    }
    else
    {
        const uint64_t bytes = UINT64_C(256) << 10;
        const long page = sysconf(_SC_PAGESIZE);
        uint8_t* allocation = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (allocation == MAP_FAILED || page <= 0)
        {
            perror("anonymous allocation");
        }
        else
        {
            // The writer's small scratch prefix uses base pages. This advice does not populate them.
            errno = 0;
            const int base_result = madvise(allocation, bytes, MADV_NOHUGEPAGE);
            const int base_error = errno;
            struct rusage before, populated, written;
            const bool before_ok = getrusage(RUSAGE_SELF, &before) == 0;
            errno = 0;
            const int advice_result = advise ? madvise(allocation, bytes, MADV_POPULATE_WRITE) : 0;
            const int advice_error = errno;
            const bool populated_ok = getrusage(RUSAGE_SELF, &populated) == 0;
            volatile uint8_t* first_write = allocation;
            for (uint64_t at = 0; at < bytes; at += (uint64_t)page)
            {
                first_write[at] = 0x5a;
            }
            const bool written_ok = getrusage(RUSAGE_SELF, &written) == 0;
            uint64_t witness = 0;
            for (uint64_t at = 0; at < bytes; at += (uint64_t)page)
            {
                witness += first_write[at];
            }
            printf("mode=%s\tbytes=%llu\tpage_bytes=%ld\tpages=%llu\twitness=%llu\n",
                   advise ? "populate" : "control", (unsigned long long)bytes, page,
                   (unsigned long long)((bytes + (uint64_t)page - 1) / (uint64_t)page), (unsigned long long)witness);
            printf("nohugepage\treturn=%d\terrno=%d\terror=%s\n", base_result, base_error, strerror(base_error));
            printf("populate_write\tattempted=%u\treturn=%d\terrno=%d\terror=%s\n", advise, advice_result, advice_error, strerror(advice_error));
            if (before_ok && populated_ok && written_ok)
            {
                report_usage("before", &before);
                report_usage("after_advice", &populated);
                report_usage("after_first_write", &written);
                printf("advice_delta\tminflt=%ld\tmajflt=%ld\tmaxrss_kib=%ld\n", populated.ru_minflt - before.ru_minflt,
                       populated.ru_majflt - before.ru_majflt, populated.ru_maxrss - before.ru_maxrss);
                printf("first_write_delta\tminflt=%ld\tmajflt=%ld\tmaxrss_kib=%ld\n", written.ru_minflt - populated.ru_minflt,
                       written.ru_majflt - populated.ru_majflt, written.ru_maxrss - populated.ru_maxrss);
                result = 0;
            }
            else
            {
                fputs("getrusage failed\n", stderr);
            }
            munmap(allocation, bytes);
        }
    }
    return result;
}
