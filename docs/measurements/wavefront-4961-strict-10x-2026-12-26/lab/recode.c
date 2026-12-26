// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Differential format probes only. Never timed. Deliberately cover the
// whole decoder, including representable fields the C producer rarely
// combines. The bytes are compared as data and are not executed.
#define BUSTER_WF_ENABLE_TRACE 0
#include <buster/compiler/c_wavefront.c>

static WfEngine e;
static uint8_t bytes[131072];
static WfBranchPatch patches[8192];
static WfObjReloc relocs[8192];
static uint32_t labels[BUSTER_WF_LABEL_OFF_CAP + 1u];
static WfObjSym syms[256];
static uint32_t sequence;
static uint32_t group;
static uint64_t sealed;

static void append(const void* buf, size_t size)
{
    if (fwrite(buf, 1, size, stdout) != size)
    {
        abort();
    }
}

static void drain(void)
{
    if (e.mop_count)
    {
        const uint32_t pending = e.mop_count;
        wf_encode_flush(&e);
        if (e.failed || e.text_used > sizeof(bytes) || e.mop_count || e.patch_count >= 8192 || e.reloc_count >= 8192)
        {
            abort();
        }
        const uint32_t h[] = { pending, e.text_used, e.reloc_count, e.patch_count, e.null_tests };
        append(h, sizeof(h));
        append(bytes, e.text_used);
        append(labels, 256u * sizeof(labels[0]));
        append(relocs, e.reloc_count * sizeof(relocs[0]));
        append(patches, e.patch_count * sizeof(patches[0]));
        group += 1u;
        e.patch_count = 0u;
        e.reloc_count = 0u;
        e.text_used = 0u;
        memset(relocs, 0, sizeof(relocs));
        memset(patches, 0, sizeof(patches));
        memset(labels, 0, 256u * sizeof(labels[0]));
        e.outside_fns += 1u;
    }
}

static void produce(uint64_t rec)
{
    const uint32_t at = e.mop_count;
    if ((sequence & 3u) == 0u)
    {
        wf_emit_mop_fast(&e, rec);
    }
    else if ((sequence & 3u) == 1u)
    {
        wf_store_mop32(&e, at, (uint32_t)rec, (uint32_t)(rec >> 32));
        e.mop_count += 1u;
    }
    else if ((sequence & 3u) == 2u)
    {
        wf_emit_mop(&e, rec);
    }
    else
    {
        wf_mop_put(&e, at, rec);
        e.mop_count += 1u;
    }
    sealed += ((uint32_t)e.mops[at]) >> 31;
    sequence += 1u;
    if (e.mop_count >= 2048u + (group % 17u))
    {
        drain();
    }
}

int main(void)
{
    e.text = bytes;
    e.text_cap = sizeof(bytes);
    e.syms = syms;
    e.patches = patches;
    e.relocs = relocs;
    e.patch_cap = sizeof(patches) / sizeof(patches[0]);
    e.reloc_cap = sizeof(relocs) / sizeof(relocs[0]);
    e.label_off = labels;
    const int32_t edge[] = { 0, 1, -1, 126, 127, 128, -128, -129, 255, 256, -256, 16384, -65535, INT32_MIN, INT32_MAX };
    for (unsigned op = 0; op < 64; ++op)
    {
        for (unsigned j = 0; j < sizeof(edge) / sizeof(edge[0]); ++j)
        {
            for (unsigned regs = 0; regs < 256u; ++regs)
            {
                const unsigned aux = op == WF_MOP_SETCC || op == WF_MOP_JCC_REL32 ||
                                     op == WF_MOP_LEA_SIB || op == WF_MOP_ADD_MI8 ? regs & 15u : 0u;
                const bool rel = op == WF_MOP_CALL_REL32 || op == WF_MOP_LEA_RIP || op == WF_MOP_LOAD_RIP;
                const bool jump = op == WF_MOP_JMP_REL32 || op == WF_MOP_JCC_REL32;
                const unsigned flags = rel ? BUSTER_WF_MOP_FLAG_RELOC : jump ? BUSTER_WF_MOP_FLAG_BRANCH :
                                       op == WF_MOP_LABEL ? BUSTER_WF_MOP_FLAG_LABEL : 0u;
                const int32_t imm = flags ? (int32_t)regs : edge[j];
                for (unsigned size = 0; size < 4; ++size)
                {
                    produce(wf_mop_pack(op, size, regs & 15u, regs >> 4, aux, flags, imm));
                }
            }
        }
        drain();
    }
    // Mixed lanes, every tail length, SIB slots, raw, symbol and label slots.
    uint32_t state = 0x147529u;
    for (unsigned n = 1u; n <= 256u; ++n)
    {
        for (unsigned k = 0; k < n; ++k)
        {
            state = 1664525u * state + 1013904223u;
            const unsigned choice = (state >> 28) & 7u;
            const int32_t imm = edge[(state >> 6) % (sizeof(edge) / sizeof(edge[0]))];
            unsigned src = (state >> 14) & 15u;
            unsigned dest = (state >> 18) & 15u;
            if (choice == 0)
            {
                produce(wf_mop_pack(WF_MOP_NOP, 0u, 0u, 0u, 1u + (state & 3u), BUSTER_WF_MOP_FLAG_RAW, imm));
            }
            else if (choice == 1)
            {
                produce(wf_mop_pack(WF_MOP_LEA_RIP, 3u, dest, 0u, state & 1u, BUSTER_WF_MOP_FLAG_RELOC, dest));
            }
            else if (choice == 2)
            {
                produce(wf_mop_pack(WF_MOP_JCC_REL32, 2u, 0u, 0u, src, BUSTER_WF_MOP_FLAG_BRANCH, dest));
            }
            else if (choice == 3)
            {
                produce(wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, dest));
            }
            else
            {
                const unsigned code[] = { WF_MOP_LOAD_DISP, WF_MOP_STORE_DISP8, WF_MOP_STORE_DISP16, WF_MOP_MOV_RI32 };
                produce(wf_mop_pack(code[choice - 4u], 2u + (state & 1u), dest, src, 0u, 0u, imm));
            }
        }
        drain();
    }
    // Late external null tests must see the register transfer and the test.
    for (unsigned reg = 0u; reg < 16u; ++reg)
    {
        for (unsigned next = 0u; next < 16u; ++next)
        {
            for (unsigned cc = 0u; cc < 16u; ++cc)
            {
                produce(wf_mop_pack(WF_MOP_LEA_RIP, 3u, reg, 0u, 0u, BUSTER_WF_MOP_FLAG_RELOC, 1));
                if (reg != next)
                {
                    produce(wf_mop_pack(WF_MOP_MOV_RR, 3u, next, reg, 0u, 0u, 0));
                }
                produce(wf_mop_pack(WF_MOP_TEST_RR, 3u, next, next, 0u, 0u, 0));
                produce(wf_mop_pack(WF_MOP_SETCC, 2u, next, 0u, cc, 0u, 0));
            }
        }
        drain();
    }
    fprintf(stderr, "%u records in %u groups. %lu physical, %u null tests.\n", sequence, group, sealed, e.null_tests);
    return ferror(stdout) != 0;
}
