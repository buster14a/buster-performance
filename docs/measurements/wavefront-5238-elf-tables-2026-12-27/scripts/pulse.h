// Isolate the initial and sustained production table writers in a separate diagnostic build.
#pragma once
#include <stdint.h>
#include <linux/perf_event.h>

typedef struct Snap
{
    uint64_t count;
    uint64_t enabled;
    uint64_t running;
    uint64_t cycles;
    uint64_t insns;
    uint64_t ns;
    uint64_t energy;
} Snap;

typedef struct Pulse
{
    Snap points[5];
    uint32_t warm;
    uint32_t names;
    uint32_t relocs;
    int leader;
    int rapl;
} Pulse;

#ifndef OFFLINE
static Pulse pulse;

__attribute__((noinline)) static uint64_t pulse_clock(void)
{
    long now[2];
    if (wf_sys_call3(SYS_clock_gettime, 4, (long)now, 0) != 0)
    {
        wf_sys_exit(91);
    }
    return now[0] * UINT64_C(1000000000) + now[1];
}

__attribute__((noinline)) static void pulse_sample(unsigned point)
{
    Snap* s = &pulse.points[point];
    if (pulse.rapl >= 0 && wf_sys_read_raw(pulse.rapl, &s->energy, sizeof(uint64_t)) != sizeof(uint64_t))
    {
        wf_sys_exit(92);
    }
    s->ns = pulse_clock();
    if (wf_sys_read_raw(pulse.leader, s, 5u * sizeof(uint64_t)) != 5u * sizeof(uint64_t) || s->count != 2u)
    {
        wf_sys_exit(93);
    }
}

__attribute__((noinline)) static void pulse_warmup(WfEngine* eng)
{
    // On this host, /sys/bus/event_source/devices/power/{type,cpumask,events/energy-pkg} = 14,0,0x02.
    struct perf_event_attr power = { .type = 14u, .size = sizeof(power), .config = 2u };
    pulse.rapl = (int)wf_sys_call6(SYS_perf_event_open, (long)&power, -1, 0, -1, 0, 0);
    pulse.leader = -1;
    for (unsigned i = 0u; i < 2u; i += 1u)
    {
        struct perf_event_attr a = {
            .type = PERF_TYPE_HARDWARE,
            .size = sizeof(a),
            .config = i == 0 ? PERF_COUNT_HW_CPU_CYCLES : PERF_COUNT_HW_INSTRUCTIONS,
            .read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING,
            .exclude_kernel = 1u,
            .exclude_hv = 1u,
        };
        const long fd = wf_sys_call6(SYS_perf_event_open, (long)&a, 0, -1, pulse.leader, 0, 0);
        if (fd < 0)
        {
            wf_sys_exit(94);
        }
        pulse.leader = i == 0u ? (int)fd : pulse.leader;
    }
    if (eng->elf_map != NULL || eng->sec_obj_count != 0u || eng->init_fn_count != 0u)
    {
        wf_sys_exit(95);
    }
    pulse.names = eng->sym_count;
    pulse.relocs = eng->reloc_count + eng->data_reloc_count;
    const uint64_t stop = pulse_clock() + UINT64_C(150000000);
    do
    {
        uint32_t frame_size = 0u;
        uint32_t fdes = 0u;
        if (eng->sym_alias_count != 0u)
        {
            wf_eh_mark_aliases(eng);
        }
        if (!wf_eh_frame_measure(eng, &frame_size, &fdes) || frame_size == 0u || fdes == 0u)
        {
            wf_sys_exit(96);
        }
        pulse.warm += 1u;
    } while (pulse_clock() < stop);
    pulse_sample(0);
}

static void pulse_close(void)
{
    pulse_sample(4);
    if (wf_sys_write_raw(STDOUT_FILENO, &pulse, sizeof(pulse)) != sizeof(pulse))
    {
        wf_sys_exit(97);
    }
}
#endif
