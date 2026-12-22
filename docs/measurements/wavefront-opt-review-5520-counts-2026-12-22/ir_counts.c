// What a WFIRBIN1 dump holds: rows a function, phis and phi arguments K-LiveDCE finds dead, and structs passed by value.
//   ir_counts DUMP [FUNCTION...]    also prints the phi line for each FUNCTION
#include "census.h"

typedef struct Phis
{
    uint64_t phis, dead_phis, args, dead_args;
} Phis;

static void print_phis(const char* name, const Phis* p)
{
    printf("%-18s phis %6lu, dead %6lu (%.1f%%); arguments %7lu, of dead phis %7lu (%.1f%%)\n", name, p->phis, p->dead_phis,
           100.0 * (double)p->dead_phis / (double)p->phis, p->args, p->dead_args, 100.0 * (double)p->dead_args / (double)p->args);
}

static int by_value(const void* a, const void* b)
{
    const uint32_t x = *(const uint32_t*)a, y = *(const uint32_t*)b;
    return (x > y) - (x < y);
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        die("usage", "ir_counts DUMP [FUNCTION...]");
    }
    load_dump(argv[1]);
    const uint32_t functions = mod.func_count;
    uint32_t* const rows = malloc((size_t)functions * 4u);
    uint64_t all_rows = 0, blocks = 0;
    Phis total = { 0 };
    for (uint32_t fi = 0; fi < functions; fi++)
    {
        const WfOptFunc* const fn = &mod.funcs[fi];
        const WfOptB2FuncOut out = run_b2(fi, WF_B2_K_LIVE);
        Phis mine = { 0 };
        for (uint32_t i = 0; i < fn->inst_count; i++)
        {
            if (is_phi(fn, i))
            {
                const uint32_t args = phi_arg_count(fn, i);
                const bool dead = !is_live(&out, i);
                mine.phis += 1u;
                mine.args += args;
                mine.dead_phis += dead;
                mine.dead_args += dead ? args : 0u;
            }
        }
        total.phis += mine.phis;
        total.args += mine.args;
        total.dead_phis += mine.dead_phis;
        total.dead_args += mine.dead_args;
        rows[fi] = fn->inst_count;
        all_rows += fn->inst_count;
        blocks += fn->block_count;
        for (int a = 2; a < argc; a++)
        {
            if (strcmp(argv[a], fn_name(fi)) == 0)
            {
                print_phis(argv[a], &mine);
            }
        }
    }
    print_phis("all functions", &total);
    qsort(rows, functions, 4u, by_value);
    printf("functions %u, rows %lu, blocks %lu; rows a function: median %u, mean %.0f, largest %u\n", functions, all_rows, blocks,
           rows[functions / 2u], (double)all_rows / functions, rows[functions - 1u]);
    for (uint32_t fi = 0; fi < functions; fi++)
    {
        const WfOptFunc* const fn = &mod.funcs[fi];
        uint32_t params = 0, args = 0, returns = 0, least = UINT32_MAX, most = 0;
        for (uint32_t i = 0; i < fn->inst_count; i++)
        {
            params += fn->insts[i].op == WF_IR_OP_PARAM && fn->insts[i].ty == WF_IR_TY_AGG;
            if (is_call(fn, i))
            {
                const uint32_t first = wf_ir_aux_lo(fn->aux[i].imm_u64), count = wf_ir_aux_hi(fn->aux[i].imm_u64);
                returns += fn->insts[i].ty == WF_IR_TY_AGG;
                for (uint32_t k = 0; k < count; k++)
                {
                    const uint32_t v = fn->call_args[first + k];
                    if (v < fn->inst_count && fn->insts[v].ty == WF_IR_TY_AGG)
                    {
                        args += 1u;
                        const uint32_t bytes = wf_ir_aux_lo(fn->aux[v].imm_u64);
                        least = bytes < least ? bytes : least;
                        most = bytes > most ? bytes : most;
                    }
                }
            }
        }
        if (params + args + returns != 0u)
        {
            printf("struct by value: %-20s takes %u, gets back %u, passes %u", fn_name(fi), params, returns, args);
            if (args != 0u)
            {
                printf(least == most ? " of %u bytes" : " of %u to %u bytes", least, most);
            }
            printf("\n");
        }
    }
    return 0;
}
