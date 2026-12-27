// Feed the same cases to each revision of the production emitter. Compare stdout byte for byte.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <buster/base.h>
#include <buster/compiler/opt/b2.h>
#include <buster/compiler/opt/b2_score.c>
#include <buster/compiler/opt/b2_soa.c>
#include <buster/compiler/opt/x86_64/enc.c>
#include <buster/compiler/opt/x86_64/emit.c>

static uint32_t cases, refusals;
static void capture(const WfEmit* e)
{
    const char* const why = e->refused != NULL ? e->refused : "";
    const uint32_t n[] = { e->op_count, e->label_count, e->stub_count };
    fwrite(n, sizeof(n), 1, stdout);
    fwrite(why, strlen(why) + 1, 1, stdout);
    fwrite(e->ops, sizeof(*e->ops), e->op_count, stdout);
    fwrite(e->stubs, sizeof(*e->stubs), e->stub_count, stdout);
    fwrite(e->out->label_op, sizeof(uint32_t), e->label_count, stdout);
    cases += 1u;
    refusals += e->refused != NULL;
}

static void setup(WfEmit* e, bool wide)
{
#ifdef OLD
    e->special = wide ? wf_ke_each : wf_ke_special;
#else
    e->check_each = wide;
#endif
}

// All condition codes (including ordered equality and unordered inequality), critical-edge choices,
// repeated targets, and which side, if any, is the next block in memory.
static void edges(void)
{
    for (uint32_t t = 0u; t < 2u * 16u * 4u * 4u * 2u * 3u; ++t)
    {
        const uint32_t cc = t & 15u, arrows = (t >> 4) & 3u, joins = (t >> 6) & 3u;
        uint32_t succ[] = { 1u, (t & 256u) != 0u ? 1u : 2u };
        WfOptBlock blocks[] = { { .succ_count = 2u }, { .pred_count = 1u + (joins & 1u) }, { .pred_count = 1u + (joins >> 1) } };
        WfOptFunc fn = { .succs = succ, .blocks = blocks, .block_count = 3u, .succ_count = 2u };
        uint32_t off[] = { 0u, 1u }, count[] = { arrows & 1u, arrows >> 1 };
        WfOptPhysMop moves[] = {
            { .op = WF_MOP2_MOV_RR, .width = 8, .dst_reg = 7, .src0_reg = 1 },
            { .op = WF_MOP2_MOV_RR, .width = 8, .dst_reg = 6, .src0_reg = 2 }
        };
        WfOptB2FuncOut b2 = { .edge_mop_count = count[0] + count[1], .edge_mops = moves, .edge_mop_off = off, .edge_mop_cnt = count };
        uint32_t labels[8] = { 0 };
        WfOptEmitOut out = { .label_op = labels };
        WfOptPhysMop ops[20];
        WfEmitStub stubs[2];
        WfEmit e = { .fn = &fn, .b2 = &b2, .out = &out, .ops = ops, .op_cap = 16u, .label_count = 3u,
                     .label_cap = 8u, .stubs = stubs, .next_label = (t >> 9) % 3u };
        setup(&e, t >= 1536u);
        wf_ke_cond(&e, (uint8_t)cc);
        capture(&e);
    }
}

// A different mixture of expanded and plain operations for each seed. The last row is against an ASan red zone.
// Try enough room for every group and a range of small capacities to exercise the exact point of refusal.
static void batches(void)
{
    static const WfOptPhysMop choices[] = {
        { .op = WF_MOP2_MOV_RR, .width = 8, .dst_reg = 2, .src0_reg = 1 },
        { .op = WF_MOP2_SPILL_STORE, .width = 8, .src0_reg = 6, .flags = BUSTER_WF_PMOP_F_MEM_FRAME, .disp = -32 },
        { .op = WF_MOP2_RELOAD_LOAD, .width = 8, .dst_reg = 7, .flags = BUSTER_WF_PMOP_F_MEM_FRAME, .disp = -40 },
        { .op = WF_MOP2_ADD_RR, .width = 8, .dst_reg = 2, .src0_reg = 2, .src1_reg = 3 },
        { .op = WF_MOP2_NOP }, { .op = WF_MOP2_MOV_UNDEF }, { .op = WF_MOP2_MOV_RI32, .width = 4, .dst_reg = 1, .disp = -13 },
        { .op = WF_MOP2_XCHG_RR, .width = 8, .dst_reg = 2, .src0_reg = 1 },
    };
    for (uint32_t n = 0u; n <= 65u; ++n)
    {
        WfOptPhysMop* const input = malloc((size_t)n * sizeof(*input));
        for (uint32_t seed = 0u; seed < 128u; ++seed)
        {
            uint32_t state = seed;
            for (uint32_t k = 0u; k < n; ++k)
            {
                state = 1664525u * state + 1013904223u;
                input[k] = choices[seed < 8u ? seed : (state >> 29)];
            }
            for (uint32_t cap = 0u; cap < 4u; ++cap)
            {
                uint32_t labels[8] = { 0 };
                WfOptEmitOut out = { .label_op = labels };
                WfOptB2FuncOut b2 = { 0 };
                WfOptPhysMop ops[150];
                WfEmitStub stubs[2];
                WfEmit e = { .b2 = &b2, .out = &out, .ops = ops, .stubs = stubs, .bias = 16,
                             .op_cap = cap == 0u ? 146u : cap == 1u ? n : cap == 2u ? n / 2u : 3u + (seed % 4u) };
                setup(&e, seed >= 64u);
                wf_ke_ops(&e, input, n);
                capture(&e);
            }
        }
        free(input);
    }
}

int main(void)
{
    edges();
    batches();
    fprintf(stderr, "%u cases, %u refusals\n", cases, refusals);
    return fflush(stdout) == 0 && !ferror(stdout) ? 0 : 1;
}
