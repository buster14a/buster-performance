// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Boundary checks for PR #6521. Each input and the slab end at inaccessible pages.
#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>
#include <buster/base.h>
#include <buster/compiler/c_wavefront_opt_b2.h>

static void check_case(uint8_t* mem, size_t page, uint32_t n, uint32_t homes, uint32_t mode)
{
    static const uint8_t ops[] = { WF_IR_OP_COND_BR, WF_IR_OP_BR_TABLE, WF_IR_OP_INDIRECT_BR };
    WfOptBlock block = { .inst_count = n, .hw_count = homes };
    WfOptFunc fn = {
        .insts = (WfOptInst*)(mem + page - n * sizeof(WfOptInst)),
        .aux = (WfOptInstAux*)(mem + 3u * page - n * sizeof(WfOptInstAux)),
        .inst_count = n, .home_tys = mem + 5u * page - homes, .home_count = homes,
        .block_count = 1u, .blocks = &block, .home_write_count = homes,
    };
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        fn.insts[i] = (WfOptInst){ (uint8_t)(i + 1u), (uint8_t)~i, (uint16_t)(0xfff0u + i),
                                   UINT32_MAX - i, i ^ 0x80000000u, i + 0x12345678u };
        fn.aux[i] = (WfOptInstAux){ (UINT64_C(0xff00ff0000000000) ^ ((uint64_t)i << 32)) | i,
                                    i ^ 0x5a5a1234u, i ^ 0xdeadbeefu };
    }
    for (uint32_t h = 0u; h < homes; h += 1u)
    {
        fn.home_tys[h] = (h & 1u) ? WF_IR_TY_F32 : WF_IR_TY_PTR;
    }
    if (n != 0u)
    {
        fn.insts[n - 1u].op = ops[mode / 4u];
        const uint32_t ids[] = { n - 1u, n, n + homes - 1u, n + homes };
        fn.insts[n - 1u].op0 = ids[mode % 4u];
    }
    const bool copy = n != 0u && homes != 0u && (mode % 4u == 1u || mode % 4u == 2u);
    const uint32_t values = n + homes + (copy ? 1u : 0u);
    const size_t pad = values == 0u ? 64u : ((values + 63u) / 64u) * 64u;
    const size_t bytes = 64u + 32u * pad;
    assert(bytes <= 4u * page);
    WfOptIrArena arena = { .base = mem + 10u * page - bytes, .cap = bytes, .used = 1u, .high_water = bytes };
    memset(arena.base, 0xa5, bytes);
    WfOptSoAFunc sf;
    assert(wf_b2_soa_build_func(&arena, &fn, &sf));
    assert(arena.used == bytes && arena.base[63] == 0xa5u);
    assert(sf.val_count == values && sf.val_pad == pad);
    const uintptr_t addresses = (uintptr_t)sf.op | (uintptr_t)sf.ty | (uintptr_t)sf.flags | (uintptr_t)sf.op0 |
        (uintptr_t)sf.op1 | (uintptr_t)sf.op2 | (uintptr_t)sf.imm_u64 | (uintptr_t)sf.alias_id | (uintptr_t)sf.meta;
    assert((addresses & 63u) == 0u);
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const WfOptInst row = { sf.op[i], sf.ty[i], sf.flags[i], sf.op0[i], sf.op1[i], sf.op2[i] };
        const WfOptInstAux extra = { sf.imm_u64[i], sf.alias_id[i], sf.meta[i] };
        assert(memcmp(&row, fn.insts + i, sizeof(row)) == 0);
        assert(memcmp(&extra, fn.aux + i, sizeof(extra)) == 0);
    }
    if (homes > 0u)
    {
        assert(memcmp(sf.ty + n, fn.home_tys, homes) == 0);
    }
    if (copy)
    {
        assert(sf.ty[values - 1u] == WF_IR_TY_I64);
    }
    for (uint32_t i = n; i < pad; i += 1u)
    {
        assert(sf.op[i] == 0u && sf.flags[i] == 0u && (i < values || sf.ty[i] == 0u));
        assert(sf.op0[i] == UINT32_MAX && sf.op1[i] == UINT32_MAX && sf.op2[i] == UINT32_MAX);
        assert(sf.imm_u64[i] == 0u && sf.alias_id[i] == 0u && sf.meta[i] == 0u);
    }
    arena.used = 1u;
    arena.cap -= 1u;
    assert(!wf_b2_soa_build_func(&arena, &fn, &sf) && arena.used == 1u);
}

int main(void)
{
    const size_t page = (size_t)sysconf(_SC_PAGESIZE);
    assert(page >= 4096u);
    uint8_t* const mem = mmap(NULL, 11u * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(mem != MAP_FAILED);
    const uint32_t guards[] = { 1u, 3u, 5u, 10u };
    for (size_t i = 0u; i < sizeof(guards) / sizeof(guards[0]); i += 1u)
    {
        assert(mprotect(mem + guards[i] * page, page, PROT_NONE) == 0);
    }
    const uint32_t counts[] = { 0u, 1u, 2u, 63u, 64u, 65u, 129u };
    uint32_t cases = 0u;
    for (uint32_t n = 0u; n <= 256u; n += 1u)
    {
        for (size_t h = 0u; h < sizeof(counts) / sizeof(counts[0]); h += 1u)
        {
            for (uint32_t mode = 0u; mode < 12u; mode += 1u)
            {
                check_case(mem, page, n, counts[h], mode);
                cases += 1u;
            }
        }
    }
    WfOptIrArena arena = { .base = mem, .cap = page };
    WfOptSoAFunc sf;
    WfOptFunc overflow = { .inst_count = UINT32_MAX };
    assert(!wf_b2_soa_build_func(&arena, &overflow, &sf) && arena.used == 0u);
    overflow.home_count = 2u;
    assert(!wf_b2_soa_build_func(&arena, &overflow, &sf) && arena.used == 0u);
    assert(munmap(mem, 11u * page) == 0);
    printf("PASS %u guard-page cases and two count overflows\n", cases);
    return 0;
}
