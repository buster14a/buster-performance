#define main b2_test_main
#include "wf_opt_b2_test.c"
#undef main

static void cfg_census(const WfOptModule* mod, const WfOptFunc* fn)
{
    const WfOptSymbol* sym = &mod->syms[fn->sym_id];
    uint32_t hist[8] = {0};
    printf("fn %.*s blocks=%u loops=%u\n", (int)sym->name_len, mod->str_pool + sym->name_off, fn->block_count, fn->loop_count);
    for (uint32_t b = 0; b < fn->block_count; b++)
    {
        const WfOptBlock* blk = &fn->blocks[b];
        uint32_t sc = blk->succ_count;
        hist[sc < 7 ? sc : 7]++;
        if (sc > 2)
        {
            /* distinct successors */
            uint32_t distinct = 0;
            for (uint32_t s = 0; s < sc; s++)
            {
                bool dup = false;
                for (uint32_t t = 0; t < s; t++) dup |= fn->succs[blk->succ_off + s] == fn->succs[blk->succ_off + t];
                distinct += !dup;
            }
            const WfOptInst* term = &fn->insts[blk->inst_off + blk->inst_count - 1];
            printf("  multiway bb=%u depth=%u succ=%u distinct=%u preds=%u term_op=%u insts=%u\n", b, blk->loop_depth, sc, distinct, blk->pred_count, term->op, blk->inst_count);
        }
        if (blk->pred_count > 20)
        {
            printf("  bigjoin bb=%u depth=%u preds=%u succ=%u insts=%u phis=%u\n", b, blk->loop_depth, blk->pred_count, sc, blk->inst_count, blk->phi_count);
        }
    }
    printf("  succ hist: 0:%u 1:%u 2:%u 3:%u 4:%u 5:%u 6:%u 7+:%u\n", hist[0], hist[1], hist[2], hist[3], hist[4], hist[5], hist[6], hist[7]);
}

int main(int argc, char** argv)
{
    size_t len = 0;
    uint8_t* buf = b2_read_file(argv[1], &len);
    WfOptModule mod;
    memset(&mod, 0, sizeof(mod));
    if (buf == NULL || !wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u, 32u * 1024u * 1024u, 131072u) || !wf_opt_load_bin(buf, len, &mod))
    {
        fprintf(stderr, "load fail\n");
        return 1;
    }
    for (uint32_t fi = 0; fi < mod.func_count; fi++)
    {
        if (b2_func_name_eq(&mod, &mod.funcs[fi], argv[2]))
        {
            cfg_census(&mod, &mod.funcs[fi]);
        }
    }
    return 0;
}
