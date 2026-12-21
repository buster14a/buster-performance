// Gate-1 helper (buster#5701): rows of a WFIR dump by opcode and by leaf class.
#include "c_wavefront_opt_ir.c"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    int rc = 1;
    size_t len = 0u;
    uint8_t* buf = NULL;
    FILE* const fp = argc == 2 ? fopen(argv[1], "rb") : NULL;
    if (fp != NULL)
    {
        fseek(fp, 0, SEEK_END);
        const long sz = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        buf = (uint8_t*)malloc((size_t)sz);
        len = fread(buf, 1u, (size_t)sz, fp);
        fclose(fp);
    }
    static WfOptModule mod;
    static uint64_t hist[256];
    uint64_t rows = 0u;
    uint64_t tagged = 0u;
    if (buf != NULL && len != 0u &&
        wf_opt_mod_init_ex(&mod, 2048u * 1024u * 1024u, 65536u, 65536u, 131072u, 16u * 1024u * 1024u, 128u * 1024u * 1024u, 524288u) &&
        wf_opt_load_bin(buf, len, &mod))
    {
        for (uint32_t f = 0u; f < mod.func_count; f += 1u)
        {
            const WfOptFunc* const fn = &mod.funcs[f];
            for (uint32_t i = 0u; i < fn->inst_count; i += 1u)
            {
                const WfOptInst* const in = &fn->insts[i];
                hist[in->op] += 1u;
                rows += 1u;
                const uint32_t ops[3] = {in->op0, in->op1, in->op2};
                for (uint32_t k = 0u; k < 3u; k += 1u)
                {
                    tagged += (ops[k] & UINT32_C(0xC0000000)) == UINT32_C(0x80000000) ? 1u : 0u;
                }
            }
        }
        printf("rows\t%llu\n", (unsigned long long)rows);
        printf("tagged_operands\t%llu\n", (unsigned long long)tagged);
        printf("ICONST\t%llu\nFCONST\t%llu\nSYMADDR\t%llu\nALLOCA\t%llu\nUNDEF\t%llu\nPHI\t%llu\n",
               (unsigned long long)hist[WF_IR_OP_ICONST], (unsigned long long)hist[WF_IR_OP_FCONST], (unsigned long long)hist[WF_IR_OP_SYMADDR],
               (unsigned long long)hist[WF_IR_OP_ALLOCA], (unsigned long long)hist[WF_IR_OP_UNDEF], (unsigned long long)hist[WF_IR_OP_PHI]);
        rc = 0;
    }
    return rc;
}
