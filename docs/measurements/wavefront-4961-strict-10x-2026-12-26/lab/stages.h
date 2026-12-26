// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Measure the existing nested production boundaries, leaving trace mode off.
// Read once to end an interval and once more to begin the next one. User
// events only. Never count the group read's kernel work as compiler work.
#include "events.h"

typedef struct StageAccount StageAccount;
struct StageAccount
{
    uint64_t before[7];
    uint64_t totals[10][5];
    int fd;
    unsigned current;
    unsigned group;
};
static StageAccount meter;

static inline void stage_read(uint64_t* values)
{
    const long got = wf_sys_call3(SYS_read, meter.fd, (long)values, 7 * 8);
    if (got != 7 * 8 || values[0] != 4u || values[1] != values[2])
    {
        wf_sys_exit(91);
    }
}

static void stage_begin(const char* path)
{
    const unsigned last = (uint8_t)path[strlen(path) - 1u];
    const unsigned group = last >= '0' && last <= '8' ? last - '0' : 0u;
    meter.current = 9u;
    meter.group = group;
    for (unsigned i = 0u; i < 4u; ++i)
    {
        struct perf_event_attr a = {
            .type = PERF_TYPE_RAW,
            .size = sizeof(a),
            .config = events[group].events[i],
            .read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING,
            .disabled = i == 0u,
            .pinned = i == 0u,
            .exclude_kernel = 1u,
            .exclude_hv = 1u,
        };
        const long fd = wf_sys_call6(SYS_perf_event_open, (long)&a, 0, -1, i == 0u ? -1 : meter.fd, 0, 0);
        if (fd < 0 || events[group].mode[i] != 'u')
        {
            wf_sys_exit(90);
        }
        if (i == 0u)
        {
            meter.fd = (int)fd;
        }
    }
    if (wf_sys_call3(SYS_ioctl, meter.fd, PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP) != 0)
    {
        wf_sys_exit(92);
    }
    stage_read(meter.before);
}

__attribute__((noinline)) static unsigned stage_switch(unsigned id)
{
    const unsigned old = meter.current;
    if (old != id)
    {
        uint64_t end[7];
        stage_read(end);
        ++meter.totals[old][0];
        for (unsigned i = 0u; i < 4u; ++i)
        {
            meter.totals[old][i + 1u] += end[i + 3u] - meter.before[i + 3u];
        }
        meter.current = id;
        stage_read(meter.before);
    }
    return old;
}

static void stage_report(void)
{
    if (stage_switch(10u) != 9u || meter.before[1] == 0u)
    {
        wf_sys_exit(93);
    }
    char text[2048] = "stage\t0";
    text[6] += (char)meter.group;
    size_t n = 7u;
    for (unsigned i = 0u; i < 10u; ++i)
    {
        for (unsigned j = 0u; j < 5u; ++j)
        {
            char digits[24];
            size_t len = 0u;
            uint64_t v = meter.totals[i][j];
            do
            {
                digits[len++] = (char)('0' + v % 10u);
                v /= 10u;
            }
            while (v != 0);
            text[n++] = '\t';
            while (len)
            {
                text[n++] = digits[--len];
            }
        }
    }
    text[n++] = '\n';
    if (wf_sys_call3(SYS_write, 2, (long)text, (long)n) != (long)n)
    {
        wf_sys_exit(94);
    }
}
