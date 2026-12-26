// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// One continuation per pending operation. The old top itself, rather than
// the index of a separate value stack, is the continuation to restore.
// Slot 0 holds the stop continuation. One element per active operation,
// including the one with its opcode in a register.
#ifndef BUSTER_FRAME_COUNT
#define BUSTER_FRAME_COUNT 0
#endif
typedef struct Frame Frame;
struct Frame
{
    WfVal left;
    uint32_t previous;
};
_Static_assert(BUSTER_WF_EXPR_OSP_LIMIT < 64u && sizeof(Frame) == 16u, "frame range");

// Calls, indices, statement expressions and a few slow paths inspect the
// caller's pending values for register liveness. Publish them on demand.
// A unary frame contributes no left side. A short-circuit frame already
// owns a slot in the cold metadata arrays. No scan in an ordinary reduction.
BUSTER_WF_PRESERVE_WARM_PM
static void frame_export(WfEngine* eng, const Frame* frames, uint32_t op, uint32_t depth, uint32_t count)
{
    WfVal* const slots = eng->expr_vstk + eng->expr_stk_top;
#if BUSTER_FRAME_COUNT
    work.spills++;
    work.visible += count;
#endif
    depth &= 63u;
    while (op && count)
    {
        const Frame* const item = frames + depth;
        if ((op & 0x100u) == 0u)
        {
            --count;
            if ((op & 0x80u) == 0u)
            {
                slots[count] = item->left;
#if BUSTER_FRAME_COUNT
                work.copied++;
#endif
            }
        }
        op = item->previous;
        if (depth == 0u)
        {
            break;
        }
        --depth;
    }
#if BUSTER_FRAME_COUNT
    if (count != 0u)
    {
        __builtin_trap();
    }
#endif
}
