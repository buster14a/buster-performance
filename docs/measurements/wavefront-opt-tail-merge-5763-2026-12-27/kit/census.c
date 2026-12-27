// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <buster/compiler/opt/b2.h>
#include <buster/compiler/opt/b2_soa.c>
#include <buster/compiler/opt/b2_verify.c>
#include "census.h"
static uint8_t* read_file(const char* path, size_t* len)
{
    uint8_t* buf = NULL;
    FILE* fp = fopen(path, "rb");
    if (fp != NULL)
    {
        fseek(fp, 0, SEEK_END);
        const long sz = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        buf = (uint8_t*)malloc((size_t)sz);
        if (buf != NULL && fread(buf, 1u, (size_t)sz, fp) == (size_t)sz)
        {
            *len = (size_t)sz;
        }
        fclose(fp);
    }
    return buf;
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc >= 2)
    {
        size_t len = 0u;
        uint8_t* bin = read_file(argv[1], &len);
        WfOptModule mod;
        WfOptSoAModule smod;
        WfOptB2Work work;
        memset(&mod, 0, sizeof(mod));
        if (bin != NULL &&
            wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u,
                               32u * 1024u * 1024u, 131072u) &&
            wf_opt_load_bin(bin, len, &mod, NULL, 0u) && wf_b2_soa_build_from_mod(&mod, &smod, 512u * 1024u * 1024u) &&
            wf_b2_work_init(&work, 512u * 1024u * 1024u))
        {
            rc = 0;
            work.syms = mod.syms;
            for (uint32_t fi = 0u; fi < mod.func_count && rc == 0; fi += 1u)
            {
                const WfOptFunc* fn = &mod.funcs[fi];
                WfOptB2FuncOut out;
                memset(&out, 0, sizeof(out));
                if (!wf_b2_soa_run_func(&work, &smod.funcs[fi], fi, WF_B2_K_ALL, true, &out))
                {
                    fprintf(stderr, "run failed fn %u\n", fi);
                    rc = 1;
                    break;
                }
                count_tails(&mod, fn, &out, &work.arena);
            }
            wf_b2_work_destroy(&work);
            wf_b2_soa_destroy(&smod);
            wf_opt_ir_arena_destroy(&mod.arena);
        }
        free(bin);
    }
    return rc;
}
