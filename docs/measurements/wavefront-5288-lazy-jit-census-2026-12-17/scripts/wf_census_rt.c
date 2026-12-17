// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Disposable runtime execution counter collector for buster#5288 census.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define WF_5288_MAX_GLOBAL_FNS 65536u

uint64_t __wf_5288_cnt[WF_5288_MAX_GLOBAL_FNS];
static volatile int g_wf5288_dumped = 0;

static void wf_5288_dump_counts(void)
{
    if (__sync_bool_compare_and_swap(&g_wf5288_dumped, 0, 1))
    {
        const char* const out_path = getenv("WF_5288_COUNTS_OUT");
        if (out_path != NULL && out_path[0] != '\0')
        {
            FILE* const fp = fopen(out_path, "wb");
            if (fp != NULL)
            {
                for (uint32_t i = 0u; i < WF_5288_MAX_GLOBAL_FNS; i += 1u)
                {
                    if (__wf_5288_cnt[i] != 0u)
                    {
                        fprintf(fp, "%u\t%llu\n", i, (unsigned long long)__wf_5288_cnt[i]);
                    }
                }
                fclose(fp);
            }
        }
    }
}

__attribute__((constructor))
static void wf_5288_rt_init(void)
{
    (void)atexit(wf_5288_dump_counts);
}

__attribute__((destructor))
static void wf_5288_rt_fini(void)
{
    wf_5288_dump_counts();
}

#ifdef WF_5288_WRAP_EXIT
extern void __real__exit(int status) __attribute__((noreturn));
void __wrap__exit(int status) __attribute__((noreturn));
void __wrap__exit(int status)
{
    wf_5288_dump_counts();
    __real__exit(status);
}
#endif
