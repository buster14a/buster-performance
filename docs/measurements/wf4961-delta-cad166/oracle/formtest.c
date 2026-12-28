#include <stdint.h>
#include <stdio.h>
#include <immintrin.h>
#include <buster/compiler/engine.h>
#include "reference.inc"
#include "form.inc"
static uint32_t type(unsigned a)
{
    static const uint32_t extra[6] = {0u,128u,65536u,1u<<22,(1u<<22)|65536u,0xffff80u};
    return ((a / 3u) & 127u) | extra[(a / 384u) % 6u];
}
int main(void)
{
    uint64_t checked = 0u;
    unsigned err = 0;
    for (unsigned i = 0; i < 384u * 6u; ++i)
    {
        uint32_t lt = type(i);
        uint32_t l = (i % 3u) << 4 | lt << 8;
        for (unsigned j = 0; j < 384u * 6u; ++j)
        {
            uint32_t rt = type(j);
            uint32_t r = (j % 3u) << 4 | rt << 8;
            uint32_t ls = lt & 0x70u ? 3u : lt & 3u;
            uint32_t rs = rt & 0x70u ? 3u : rt & 3u;
            uint32_t lc = wf_operand_class[lt & 127u];
            uint32_t rc = wf_operand_class[rt & 127u];
            uint32_t imm = (rt == 2u) && ((r & 32u) != 0u);
            for (unsigned k = 0; k < 4u; ++k)
            {
                unsigned expected,ld,ltc=(lc>>3u)&7u, rtc=(rc>>3u)&7u;
                if (k < 2)
                {
                    uint32_t pm = k == 0 ? UINT32_MAX : 0u;
                    expected = ((l & (lc|pm) & BUSTER_WF_BIN_CHECK) | (r & (rc|pm) & BUSTER_WF_BIN_CHECK)) != 0u ||
                     (((lc^rc)&1u)&&!imm) || ((r&0x210u)==0x10u) || ((l&r&0x20u)!=0u);
                    ld = wf_load_mop_lut[(i%3u)*8u+ltc];
                }
                else
                {
                    uint32_t lm = lt & 0x70u ? 1u<<22 : ~7u;
                    uint32_t rm = rt & 0x70u ? 1u<<22 : ~7u;
                    expected = (lt&lm) || (rt&rm) || (ls==3u && rs!=3u && !imm) || (ls<2u && (!(l&16u) || k==3u));
                    ld = imm && ls == 3u ? WF_MOP_MOV_RI32 | 192u : wf_load_mop_lut[(j%3u)*8u+rtc];
                }
                uint64_t lf = wf_operand_form[_pext_u32(l,BUSTER_WF_FORM_INDEX)];
                uint64_t rf = wf_operand_form[_pext_u32(r,BUSTER_WF_FORM_INDEX)];
                uint32_t cross = (uint32_t)(lf >> 32) & (uint32_t)(rf >> 40);
                uint32_t bad = ((l & (uint32_t)lf) | (r & (uint32_t)rf)) & BUSTER_WF_FORM_CHECK;
                static const uint32_t checks[] = {63,15,66,194};
                unsigned actual = (bad | (cross & checks[k])) != 0u;
                uint32_t size = (uint32_t)(lf>>12)&3u;
                unsigned load = k < 2u ? (uint8_t)lf : (uint8_t)rf | (uint32_t)((rf >> 8) & (size==3u?64u:0u));
                if (actual != expected || (!actual && (load != ld || size!=ls || ((lf>>8)&7)!=(lc&7) || ((rf>>8)&7)!=(rc&7))))
                {
                    if (err++ < 10u) fprintf(stderr,"rule%u l=%x r=%x got=%u ld=%u expected=%u ld=%u\n",k,l,r,actual,load,expected,ld);
                }
                ++checked;
            }
        }
    }
    printf("%lu checks, %u discrepancies\n",checked,err);
    return err != 0u;
}
