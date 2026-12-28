// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exercise the lookup in isolation. Each of its two inputs ends exactly at an inaccessible page.
#define main unused_b2_main
#include <tests/compiler/opt/b2.c>
#undef main
#include <sys/mman.h>
#include <unistd.h>

typedef enum TailCase
{
    Ordinary,
    OwnerEntry,
    SourceEntry,
    OwnerGuard,
    SourceGuard,
    OwnerCycle,
    SourceCycle,
    OwnerWork,
    SourceWork,
    SourceFallthrough,
    TailCases
} TailCase;

static bool lookup(WfOptPhysMop* owner, WfOptPhysMop* source, uint32_t count, TailCase which, bool match)
{
    WfOptBlock blocks[3] = { 0 };
    blocks[1].pred_count = 1u;
    blocks[2].pred_count = 1u;
    blocks[2].pred_off = 1u;
    blocks[1].flags = which == OwnerGuard ? BUSTER_WF_BB_PAGE_END_GUARD : which == OwnerCycle ? BUSTER_WF_BB_IN_CYCLE : 0u;
    blocks[2].flags = which == SourceGuard ? BUSTER_WF_BB_PAGE_END_GUARD : which == SourceCycle ? BUSTER_WF_BB_IN_CYCLE : 0u;
    uint32_t pred[] = { 0u, which == SourceFallthrough ? 1u : 0u };
    uint32_t entry[] = { which == OwnerEntry ? 1u : which == SourceEntry ? 2u : 0u };
    uint32_t labels[] = { 0u, 7u, 13u };
    uint32_t depths[3] = { 0 };
    uint32_t offsets[3] = { 0 };
    uint32_t lengths[] = { 0u, count, count };
    const WfOptFunc fn = {
        .blocks = blocks,
        .preds = pred,
    };
    const WfOptB2FuncOut body = {
        .rpo_order = entry,
        .loop_depth = depths,
        .bb_pmop_off = offsets,
        .bb_pmop_cnt = lengths,
        .pmops = owner,
    };
    WfOptEmitOut output = { .label_op = labels };
    WfEmit e = {
        .fn = &fn,
        .b2 = &body,
        .out = &output,
        .op_count = labels[1] + (which == OwnerWork),
        .cur_bb = 1u,
    };
    const bool first = wf_ke_same_return(&e, owner, count, 0u);
    e.cur_bb = 2u;
    e.op_count = labels[2] + (which == SourceWork);
    const bool second = wf_ke_same_return(&e, source, count, 1u);
    return !first && second == match && labels[1] == 7u && labels[2] == (match ? 7u : 13u);
}

static bool check_length(uint8_t* mem, size_t page, uint32_t count)
{
    const size_t bytes = sizeof(WfOptPhysMop) * count;
    WfOptPhysMop* const owner = (WfOptPhysMop*)(mem + page - bytes);
    uint8_t* const other = mem + 3u * page - bytes;
    WfOptPhysMop* const source = (WfOptPhysMop*)other;
    for (uint32_t i = 0u; i + 1u < count; i += 1u)
    {
        owner[i] = (WfOptPhysMop){
            .op = WF_MOP2_MOV_RI32,
            .width = 4u,
            .disp = (int32_t)i + 17,
        };
    }
    owner[count - 1u] = (WfOptPhysMop){ .op = WF_MOP2_RET };
    memcpy(other, owner, bytes);
    bool ok = true;
    for (unsigned i = 0u; ok && i < TailCases; i += 1u)
    {
        ok = lookup(owner, source, count, (TailCase)i, i == Ordinary);
        if (!ok)
        {
            fprintf(stderr, "%u ops: case %u failed\n", count, i);
        }
    }
    for (size_t bit = 0u; ok && bit < bytes * 8u; bit += 1u)
    {
        const uint8_t mask = (uint8_t)(1u << (bit % 8u));
        other[bit / 8u] ^= mask;
        ok = lookup(owner, source, count, Ordinary, false);
        other[bit / 8u] ^= mask;
        if (!ok)
        {
            fprintf(stderr, "%u ops: accepted a difference at bit %zu\n", count, bit);
        }
    }
    if (ok)
    {
        printf("%u ops: match, %u exclusions and %zu one-bit differences at page ends passed\n", count, TailCases - 1u, bytes * 8u);
    }
    return ok;
}

int main(void)
{
    const long size = sysconf(_SC_PAGESIZE);
    const size_t page = size > 0 ? (size_t)size : 0u;
    uint8_t* const mem = mmap(NULL, 4u * page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    bool ok = mem != MAP_FAILED && mprotect(mem, page, PROT_READ | PROT_WRITE) == 0 &&
              mprotect(mem + 2u * page, page, PROT_READ | PROT_WRITE) == 0;
    for (uint32_t count = 2u; ok && count <= 4u; count += 1u)
    {
        ok = check_length(mem, page, count);
    }
    if (mem != MAP_FAILED && munmap(mem, 4u * page) != 0)
    {
        ok = false;
    }
    return ok ? 0 : 1;
}
