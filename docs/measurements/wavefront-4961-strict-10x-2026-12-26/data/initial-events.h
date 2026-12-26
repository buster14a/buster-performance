// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// 9700X perf list --details. Extended event bits 11:8 go to config 35:32.
// Four pinned events, no extrapolation or scaling. Time is bit 0 in sample.
typedef struct EventGroup EventGroup;
struct EventGroup
{
    const char* name;
    const char* mode;
    uint64_t events[4];
};
static const EventGroup events[] = {
    { "core", "uuuu", { 0x76, 0xc0, 0xc2, 0xc3 } },                // cycles, instructions, branches, misses
    { "cost", "akku", { 0x76, 0x76, 0xc0, 0xc1 } },                // all cycles, kernel cycles/insns, user retired ops
    { "fetch", "uuuu", { 0x10000188e, 0x20000048f, 0x1aa, 0x2aa } }, // L1I and op-cache misses, dispatch decoder/cache
    { "fill", "uuuu", { 0xff44, 0xff43, 0xdf5a, 0xff45 } },        // DC fills, demand, HW prefetch, L1 DTLB misses
    { "mem", "uuuu", { 0x144, 0x244, 0x4844, 0x4843 } },           // DC fills by L2, local CCX, DRAM/IO, demand DRAM/IO
    { "l2", "uuuu", { 0xf864, 0xf064, 0x10000de65, 0xf045 } },     // DC accesses/hits in L2, all L2 fills, DTLB walks
    { "pipe", "uuuu", { 0x129, 0x229, 0x429, 0x7aa } },            // ld, st, ld/st, all dispatched ops
    { "stall", "uuuu", { 0x1000001a0, 0x100001ea0, 0x1000008a0, 0x76 } }, // FE, BE, empirical 08, cycles
    { "sys", "kkkk", { 0xc2, 0xc3, 0xff44, 0x4844 } },           // kernel branches, misses, DC fills, from DRAM/IO
};
#define BUSTER_GROUP_COUNT (sizeof(events) / sizeof(*events))
