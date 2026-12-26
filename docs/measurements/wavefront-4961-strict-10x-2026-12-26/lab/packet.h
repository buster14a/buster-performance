// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// P. Emit x86 bytes when the producer resolves both operands. Every slot
// is either physical or a deferred operation (control/fixup, irregular
// encodings and operands inspected by null-test lowering). Physical
// slots have the prefix, opcode and ModR/M in bytes 0..2, a tag carrying
// length and prefix suppression in byte 3 and payload in bytes 4..7.
// Byte 0 of a physical slot is always 0x40..0x4f. It can never compare
// equal to a jump or to the no-return marker. Control and symbol records
// still resolve at their actual positions after compaction.
#include "emitgen.h"
_Static_assert(WF_MOP_JCC_REL32 > 15 && WF_MOP_JMP_REL32 > 15, "control tag");
#ifndef BUSTER_PACKET_COUNTS
#define BUSTER_PACKET_COUNTS 0
#endif

BUSTER_WF_PRESERVE_WARM_PM
static uint64_t packet_bytes(uint64_t rec)
{
    const uint32_t lo = (uint32_t)rec;
    const unsigned op = lo & 63u;
    const uint32_t imm = (uint32_t)(rec >> 32);
    const unsigned kind = wf_enc_lwfmt[op];
    const unsigned f = wf_enc_flags[op];
    unsigned n = kind & 15u;
    const unsigned d = (lo >> 8) & 15u;
    const unsigned s = (lo >> 12) & 7u;
    const bool plain = (lo & 0xffff0000u) == 0u && kind < (WF_FMT_CTRL << 4) &&
                       n >= 3u && n <= 7u && !(s == 4u && (f & WF_EF_SIB_OP));
    if (plain && op != WF_MOP_TEST_RR && op != WF_MOP_MOV_RR && op != WF_MOP_CMP_RI)
    {
        const unsigned k = op | ((lo >> 2) & 0x3fc0u);
        uint32_t bytes = direct_x86[k] | ((lo >> 3) & 8u);
        const bool short_value = (int32_t)imm == (int8_t)imm;
        if ((f & WF_EF_MEM_DISP) && short_value)
        {
            const bool none = imm == 0u && s != 5u;
            bytes = (bytes & ~0x00c00000u) | (none ? 0u : 0x00400000u);
            n -= none ? 4u : 3u;
        }
        else if ((f & WF_EF_IMM8_ALU) && short_value)
        {
            bytes += 2u << 8;
            n -= 3u;
        }
        else if ((f & WF_EF_MOV_RI) && !imm)
        {
            bytes = 0xc03140u | (d >> 3) * 5u | (((d & 7u) * 9u) << 16);
            n -= 4u;
        }
        const unsigned keep = ((lo >> 8) & 0x44u) | WF_EF_NO_DROP_REX;
        const bool omit = (uint8_t)bytes == 0x40u && !(f & keep);
        const uint32_t tag = 0x80u | ((uint32_t)omit << 4) | n;
        rec = (rec & UINT64_C(0xffffffff00000000)) | (uint64_t)(tag << 24) | bytes;
    }
    return rec;
}

// Raw encodings, branch patches, large immediates with flags and control
// records must not be interpreted by the producer. Compile those tests
// away when an emitter knows the opcode.
static inline __attribute__((always_inline)) uint64_t packet_form(uint64_t rec)
{
    const bool constant = __builtin_constant_p(rec & 0xffff0000u) && (rec & 0xffff0000u) != 0u;
    return constant ? rec : packet_bytes(rec);
}
