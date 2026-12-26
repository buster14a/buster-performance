// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Direct x86 words from the ISA, independent of all input code.
// One gather per 16 elementary actions, including the two register fields.
// Completely general widths, narrowing, oddballs and symbols stay dynamic.
#define BUSTER_WF_ENABLE_TRACE 0
#include <buster/compiler/c_wavefront.c>

static uint32_t word(uint32_t op, uint32_t d, uint32_t s)
{
    const unsigned p = wf_enc_op0[op];
    const unsigned q = wf_enc_op1[op];
    const unsigned f = (wf_enc_lwfmt[op] >> 4) & 7u;
    const unsigned lo = d & 7u;
    const unsigned hi = s & 7u;
    const unsigned dr = d >> 3u;
    const unsigned sr = s >> 3u;
    const unsigned rex = 0x40u | (dr << 2) | sr;
    const unsigned mod = q | (lo << 3) | hi;
    unsigned w = 0;
    if ((wf_enc_flags[op] & WF_EF_MEM_DISP) != 0u && q != 0x80u)
    {
        abort();
    }
    switch (f)
    {
        case WF_FMT_RR_SD:
            w = 0x40u | (sr << 2) | dr | (p << 8) | ((q | (hi << 3) | lo) << 16);
            break;
        case WF_FMT_IMM32:
            w = 0x40u | dr | (p << 8) | ((q | lo) << 16);
            if ((wf_enc_flags[op] & WF_EF_IMUL_RI) != 0u)
            {
                w |= (dr << 2) | (lo << 19);
            }
            break;
        case WF_FMT_MEM_DS:
            w = rex | (p << 8) | (mod << 16);
            break;
        case WF_FMT_CTRL:
            w = p | (q << 8);
            break;
        case WF_FMT_PUSHPOP:
            w = 0x40u | dr | ((p | lo) << 8);
            break;
        case WF_FMT_0F_DS:
            w = rex | 0x0f00u | (p << 16) | (mod << 24);
            break;
        case WF_FMT_RARE:
            break;
        default:
            abort();
    }
    return w;
}

int main(void)
{
    puts("static const uint32_t direct_x86[16384] __attribute__((aligned(64))) = {");
    for (unsigned i = 0; i < 16384; ++i)
    {
        printf("0x%08xu,%c", word(i & 63u, (i >> 6) & 15u, i >> 10), (i & 7u) == 7u ? '\n' : ' ');
    }
    puts("};");
    return ferror(stdout) != 0;
}
