// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// buster#5683 part 2: static candidates for Forge's fastpath split over WFIRBIN1 dumps (measurement only).
//
// Per function of a dump:
//   need[b]  block needs a frame: a call (wf_ir_inst_is_nonleaf_call: CALL, CALL_IND, CALL_HELPER, INLINE_ASM,
//            implicit helpers, i128 div/rem), a va_* op, or a value operand that is an ALLOCA (a stack slot's
//            address). Strict mode (Forge's rule) also counts MEMCPY/MEMMOVE/MEMSET; lenient mode does not and
//            treats INLINE_ASM as frameless.
//   R        backward fixpoint from frameless RET blocks through frameless predecessors.
//   K        blocks reachable from the entry inside R (the kept half), empty when the entry is not in R.
//   E        successors of K outside K (the blocks that become `return f.slow(..)`).
//   shared   blocks of K reachable from E in the whole CFG (what both halves would hold).
//   cost     non-phi instructions of shared + 3 * |E|; a split passes Forge's rule when cost <= 8.
// No cold-block information is in WFIRBIN1, so no block is treated as cold (more candidates, not fewer).
//
// build: clang -std=c17 -O2 -march=znver5 -fno-strict-aliasing -w -I$BUSTER/src split_static.c -o split_static
// usage: split_static [--lenient] [--list] DUMP.wfir
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <buster/compiler/c_wavefront_opt_ir.c>

static int frame_inst(const WfOptFunc* fn, const WfOptInst* in, int lenient)
{
    int need = 0;
    if (wf_ir_inst_is_nonleaf_call(in))
    {
        need = !(lenient && in->op == WF_IR_OP_INLINE_ASM && (in->flags & BUSTER_WF_IR_F_IMPLICIT_HELPER) == 0u);
    }
    if (in->op >= WF_IR_OP_VA_START && in->op <= WF_IR_OP_VA_END)
    {
        need = 1;
    }
    if (!lenient && (in->op == WF_IR_OP_MEMCPY || in->op == WF_IR_OP_MEMMOVE || in->op == WF_IR_OP_MEMSET))
    {
        need = 1;
    }
    const uint8_t remap = wf_ir_op_remap_tbl[in->op];
    uint32_t ops[3] = { in->op0, in->op1, in->op2 };
    for (int k = 0; k < 3; k += 1)
    {
        const int is_val = (k == 0) ? ((remap & 1u) != 0u) : ((remap & 2u) != 0u);
        if (is_val && in->op != WF_IR_OP_ALLOCA && ops[k] < fn->inst_count && fn->insts[ops[k]].op == WF_IR_OP_ALLOCA)
        {
            need = 1;
        }
    }
    return need;
}

int main(int argc, char** argv)
{
    int lenient = 0;
    int list = 0;
    const char* path = NULL;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--lenient") == 0) lenient = 1;
        else if (strcmp(argv[i], "--list") == 0) list = 1;
        else path = argv[i];
    }
    FILE* f = path ? fopen(path, "rb") : NULL;
    if (f == NULL)
    {
        fprintf(stderr, "usage: split_static [--lenient] [--list] DUMP.wfir\n");
        return 2;
    }
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* buf = malloc((size_t)len);
    if (fread(buf, 1, (size_t)len, f) != (size_t)len) return 2;
    fclose(f);
    WfOptModule mod;
    memset(&mod, 0, sizeof(mod));
    if (!wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u,
                            32u * 1024u * 1024u, 131072u) || !wf_opt_load_bin(buf, (size_t)len, &mod))
    {
        fprintf(stderr, "load failed\n");
        return 2;
    }
    uint64_t n_fn = 0, n_call = 0, n_cand = 0, n_pass = 0, n_noret = 0;
    uint64_t hist_e[5] = { 0 };
    uint64_t pass_kept_insts = 0, cand_kept_insts = 0;
    for (uint32_t fi = 0; fi < mod.func_count; fi += 1)
    {
        const WfOptFunc* fn = &mod.funcs[fi];
        const uint32_t n = fn->block_count;
        if (n == 0) continue;
        n_fn += 1;
        uint8_t* need = calloc(n, 1);
        uint8_t* inr = calloc(n, 1);
        uint8_t* ink = calloc(n, 1);
        uint8_t* ine = calloc(n, 1);
        uint8_t* reach = calloc(n, 1);
        uint32_t* stack = malloc(sizeof(uint32_t) * (n + 1u));
        int has_call = 0;
        int has_ret = 0;
        for (uint32_t b = 0; b < n; b += 1)
        {
            const WfOptBlock* bb = &fn->blocks[b];
            for (uint32_t i = 0; i < bb->inst_count; i += 1)
            {
                const WfOptInst* in = &fn->insts[bb->inst_off + i];
                if (wf_ir_inst_is_nonleaf_call(in)) has_call = 1;
                if (frame_inst(fn, in, lenient)) need[b] = 1;
            }
        }
        uint32_t sp = 0;
        for (uint32_t b = 0; b < n; b += 1)
        {
            const WfOptBlock* bb = &fn->blocks[b];
            if (bb->inst_count > 0 && fn->insts[bb->inst_off + bb->inst_count - 1u].op == WF_IR_OP_RET)
            {
                has_ret = 1;
                if (!need[b])
                {
                    inr[b] = 1;
                    stack[sp++] = b;
                }
            }
        }
        while (sp > 0)
        {
            const uint32_t b = stack[--sp];
            const WfOptBlock* bb = &fn->blocks[b];
            for (uint32_t p = 0; p < bb->pred_count; p += 1)
            {
                const uint32_t q = fn->preds[bb->pred_off + p];
                if (q < n && !inr[q] && !need[q])
                {
                    inr[q] = 1;
                    stack[sp++] = q;
                }
            }
        }
        if (has_call) n_call += 1;
        if (!has_ret) n_noret += has_call;
        if (has_call && inr[0])
        {
            n_cand += 1;
            ink[0] = 1;
            stack[sp++] = 0;
            while (sp > 0)
            {
                const uint32_t b = stack[--sp];
                const WfOptBlock* bb = &fn->blocks[b];
                for (uint32_t s = 0; s < bb->succ_count; s += 1)
                {
                    const uint32_t t = fn->succs[bb->succ_off + s];
                    if (t < n && inr[t] && !ink[t])
                    {
                        ink[t] = 1;
                        stack[sp++] = t;
                    }
                }
            }
            uint32_t ne = 0;
            uint32_t nk = 0;
            uint64_t kept_insts = 0;
            for (uint32_t b = 0; b < n; b += 1)
            {
                if (!ink[b]) continue;
                nk += 1;
                kept_insts += fn->blocks[b].inst_count - fn->blocks[b].phi_count;
                const WfOptBlock* bb = &fn->blocks[b];
                for (uint32_t s = 0; s < bb->succ_count; s += 1)
                {
                    const uint32_t t = fn->succs[bb->succ_off + s];
                    if (t < n && !ink[t] && !ine[t])
                    {
                        ine[t] = 1;
                        ne += 1;
                        reach[t] = 1;
                        stack[sp++] = t;
                    }
                }
            }
            while (sp > 0)
            {
                const uint32_t b = stack[--sp];
                const WfOptBlock* bb = &fn->blocks[b];
                for (uint32_t s = 0; s < bb->succ_count; s += 1)
                {
                    const uint32_t t = fn->succs[bb->succ_off + s];
                    if (t < n && !reach[t])
                    {
                        reach[t] = 1;
                        stack[sp++] = t;
                    }
                }
            }
            uint64_t shared = 0;
            for (uint32_t b = 0; b < n; b += 1)
            {
                if (ink[b] && reach[b]) shared += fn->blocks[b].inst_count - fn->blocks[b].phi_count;
            }
            const uint64_t cost = shared + 3u * ne;
            const int pass = cost <= 8u;
            n_pass += (uint64_t)pass;
            hist_e[ne < 4u ? ne : 4u] += 1;
            cand_kept_insts += kept_insts;
            if (pass) pass_kept_insts += kept_insts;
            if (list)
            {
                printf("CAND\t%s\tblocks=%u\tkept_blocks=%u\tkept_insts=%llu\tentered=%u\tshared_insts=%llu\tcost=%llu\t%s\n",
                       wf_opt_mod_sym_name(&mod, fn->sym_id), n,
                       nk, (unsigned long long)kept_insts, ne,
                       (unsigned long long)shared, (unsigned long long)cost, pass ? "PASS" : "over");
            }
        }
        free(need); free(inr); free(ink); free(ine); free(reach); free(stack);
    }
    printf("mode\t%s\n", lenient ? "lenient" : "strict");
    printf("functions\t%llu\n", (unsigned long long)n_fn);
    printf("with_call\t%llu\n", (unsigned long long)n_call);
    printf("with_call_no_ret\t%llu\n", (unsigned long long)n_noret);
    printf("candidates\t%llu\n", (unsigned long long)n_cand);
    printf("pass_cost_rule\t%llu\n", (unsigned long long)n_pass);
    printf("entered_hist_1_2_3_4plus\t%llu\t%llu\t%llu\t%llu\n", (unsigned long long)hist_e[1],
           (unsigned long long)hist_e[2], (unsigned long long)hist_e[3], (unsigned long long)hist_e[4]);
    printf("kept_insts_candidates\t%llu\n", (unsigned long long)cand_kept_insts);
    printf("kept_insts_passing\t%llu\n", (unsigned long long)pass_kept_insts);
    return 0;
}
