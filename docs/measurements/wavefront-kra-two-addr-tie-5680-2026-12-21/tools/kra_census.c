// K-RA census for #5680: physical ops by certificate kind, redundant reloads within a block, edge ops by kind.
#define main b2_test_main
#include "wf_opt_b2_test.c"
#undef main

static const char* kind_name[16] = { "normal", "spill_st", "reload", "copy_rr", "xchg", "remat", "two_addr", "call", "idiv", "cas", "param", "fold_sp0", "fold_sp1", "scr_save", "scr_rest", "?" };

typedef struct Acc { uint64_t n; double w; double fw; } Acc;
static void acc_add(Acc* a, double w, double fw) { a->n++; a->w += w; a->fw += fw; }

static Acc k_body[16], k_edge[16];
static Acc rl_same, rl_other, rl_total, rl_same_nocall;
static Acc e_slot_slot, e_reg_slot, e_slot_reg, e_reg_reg, e_remat, e_xchg, e_other, e_stub;

static void sim(uint32_t* cur, const WfOptPhysMop* pm, const WfOptPhysCert* pc, uint32_t* slots, uint32_t scap)
{
    uint8_t k = pc->kind;
    if (k == WF_CERT_SPILL_STORE) { if (pc->slot < scap) slots[pc->slot] = pc->src0_val; return; }
    if (k == WF_CERT_XCHG_RR) { uint32_t t = cur[pm->dst_reg]; cur[pm->dst_reg] = cur[pm->src0_reg]; cur[pm->src0_reg] = t; return; }
    if (k == WF_CERT_SCRATCH_SAVE) { if (pc->slot < scap) slots[pc->slot] = cur[pm->src0_reg]; return; }
    if (k == WF_CERT_SCRATCH_RESTORE) { if (pc->slot < scap) cur[pm->dst_reg] = slots[pc->slot]; return; }
    if (k == WF_CERT_CALL) { for (uint32_t r = 0; r < 16; r++) if ((BUSTER_WF_B2_GPR_CALLER_MASK >> r) & 1u) cur[r] = BUSTER_WF_IR_VAL_NONE; for (uint32_t r = 16; r < 40; r++) cur[r] = BUSTER_WF_IR_VAL_NONE; }
    if (k == WF_CERT_IDIV) { cur[BUSTER_WF_B2_GPR_RAX] = cur[BUSTER_WF_B2_GPR_RDX] = BUSTER_WF_IR_VAL_NONE; }
    if (k == WF_CERT_CAS) { cur[BUSTER_WF_B2_GPR_RAX] = BUSTER_WF_IR_VAL_NONE; }
    if (pm->dst_reg < BUSTER_WF_B2_PHYS_REG_COUNT)
    {
        cur[pm->dst_reg] = pc->dst_val;
    }
}

static void census_fn(WfOptIrArena* scratch, const WfOptFunc* fn, const WfOptB2FuncOut* out)
{
    const uint32_t nb = fn->block_count;
    uint32_t* depth = calloc(nb ? nb : 1, 4);
    uint32_t* rel = calloc(nb ? nb : 1, 4);
    wf_b2_compute_exact_loop_depth(scratch, fn, out->rpo_order, out->rpo_num, out->rpo_count, depth, NULL);
    wf_b2_fanout_rel(fn, out->rpo_order, out->rpo_num, out->rpo_count, rel);
    uint32_t scap = out->spill_slot_count + 8u;
    uint32_t* slots = calloc(scap, 4);
    uint32_t cur[BUSTER_WF_B2_PHYS_REG_COUNT];
    for (uint32_t ri = 0; ri < out->rpo_count; ri++)
    {
        uint32_t b = out->rpo_order[ri];
        double w = (double)wf_b2_loop_weight(depth[b]);
        double fw = w * rel[b] / 65536.0;
        for (uint32_t r = 0; r < BUSTER_WF_B2_PHYS_REG_COUNT; r++) cur[r] = BUSTER_WF_IR_VAL_NONE;
        for (uint32_t s = 0; s < scap; s++) slots[s] = BUSTER_WF_IR_VAL_NONE;
        bool call_seen = false;
        for (uint32_t mi = 0; mi < out->bb_pmop_cnt[b]; mi++)
        {
            const WfOptPhysMop* pm = &out->pmops[out->bb_pmop_off[b] + mi];
            const WfOptPhysCert* pc = &out->pcerts[out->bb_pmop_off[b] + mi];
            if (pm->op == WF_MOP2_MOV_UNDEF || pm->op == WF_MOP2_PARAM_IN) { sim(cur, pm, pc, slots, scap); continue; }
            acc_add(&k_body[pc->kind & 15], w, fw);
            if (pc->kind == WF_CERT_RELOAD_LOAD)
            {
                acc_add(&rl_total, w, fw);
                if (cur[pm->dst_reg] == pc->dst_val) { acc_add(&rl_same, w, fw); if (!call_seen) acc_add(&rl_same_nocall, w, fw); }
                else
                {
                    bool any = false;
                    for (uint32_t r = 0; r < 16; r++) any |= cur[r] == pc->dst_val;
                    if (any) acc_add(&rl_other, w, fw);
                }
            }
            if (pc->kind == WF_CERT_CALL) call_seen = true;
            sim(cur, pm, pc, slots, scap);
        }
        const WfOptBlock* blk = &fn->blocks[b];
        for (uint32_t s = 0; s < blk->succ_count; s++)
        {
            uint32_t e = blk->succ_off + s;
            uint32_t ec = out->edge_mop_cnt[e];
            if (ec == 0) continue;
            uint32_t succ = fn->succs[e];
            double ew = (double)wf_b2_loop_weight(depth[b] < depth[succ] ? depth[b] : depth[succ]);
            double few = ew * wf_b2_fanout_share(rel[b], blk->succ_count) / 65536.0;
            if (blk->succ_count > 1 && fn->blocks[succ].pred_count > 1) acc_add(&e_stub, ew, few);
            const WfOptPhysMop* em = &out->edge_mops[out->edge_mop_off[e]];
            const WfOptPhysCert* ecc = &out->edge_certs[out->edge_mop_off[e]];
            for (uint32_t mi = 0; mi < ec; mi++)
            {
                if (em[mi].op == WF_MOP2_MOV_UNDEF) continue;
                uint8_t k = ecc[mi].kind;
                acc_add(&k_edge[k & 15], ew, few);
                if (k == WF_CERT_SPILL_STORE)
                {
                    // slot->slot when this edge stream reloaded the stored value just before (through a scratch reg)
                    bool from_slot = false;
                    for (uint32_t pj = 0; pj < mi; pj++) from_slot |= ecc[pj].kind == WF_CERT_RELOAD_LOAD && ecc[pj].dst_val == ecc[mi].src0_val && em[pj].dst_reg == em[mi].src0_reg;
                    acc_add(from_slot ? &e_slot_slot : &e_reg_slot, ew, few);
                }
                else if (k == WF_CERT_RELOAD_LOAD)
                {
                    bool to_slot = false;
                    for (uint32_t pj = mi + 1; pj < ec; pj++) to_slot |= ecc[pj].kind == WF_CERT_SPILL_STORE && ecc[pj].src0_val == ecc[mi].dst_val && em[pj].src0_reg == em[mi].dst_reg;
                    if (!to_slot) acc_add(&e_slot_reg, ew, few);
                }
                else if (k == WF_CERT_COPY_RR) acc_add(&e_reg_reg, ew, few);
                else if (k == WF_CERT_XCHG_RR) acc_add(&e_xchg, ew, few);
                else if (k == WF_CERT_REMAT) acc_add(&e_remat, ew, few);
                else acc_add(&e_other, ew, few);
            }
        }
    }
    free(depth); free(rel); free(slots);
}

static void pr(const char* name, const Acc* a) { if (a->n) printf("  %-28s %8lu  w=%12.0f  fw=%10.1f\n", name, (unsigned long)a->n, a->w, a->fw); }

int main(int argc, char** argv)
{
    size_t len = 0;
    uint8_t* buf = b2_read_file(argv[1], &len);
    WfOptModule mod; memset(&mod, 0, sizeof(mod));
    WfOptSoAModule smod; memset(&smod, 0, sizeof(smod));
    if (buf == NULL || !wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u, 32u * 1024u * 1024u, 131072u) || !wf_opt_load_bin(buf, len, &mod) || !wf_b2_soa_build_from_mod(&mod, &smod, 512u * 1024u * 1024u)) { fprintf(stderr, "load fail\n"); return 1; }
    WfOptB2Work work; memset(&work, 0, sizeof(work)); wf_b2_work_init(&work, 512u * 1024u * 1024u);
    WfOptIrArena va; memset(&va, 0, sizeof(va)); wf_opt_ir_arena_init(&va, 512u * 1024u * 1024u);
    const char* only = argc > 2 ? argv[2] : NULL;
    for (uint32_t fi = 0; fi < mod.func_count; fi++)
    {
        const WfOptFunc* fn = &mod.funcs[fi];
        if (!b2_func_name_eq(&mod, fn, only)) continue;
        WfOptB2FuncOut out; memset(&out, 0, sizeof(out));
        if (!wf_b2_soa_run_func(&work, &smod.funcs[fi], fi, WF_B2_K_LIVE | WF_B2_K_MATCH | WF_B2_K_RA, true, &out)) { fprintf(stderr, "run fail\n"); return 1; }
        census_fn(&va, fn, &out);
    }
    printf("%s %s\nbody ops by kind:\n", argv[1], only ? only : "(all)");
    for (int k = 0; k < 16; k++) pr(kind_name[k], &k_body[k]);
    printf("edge ops by kind:\n");
    for (int k = 0; k < 16; k++) pr(kind_name[k], &k_edge[k]);
    printf("edge moves by source/destination:\n");
    pr("slot->slot (reload+store)", &e_slot_slot); pr("reg->slot", &e_reg_slot); pr("slot->reg", &e_slot_reg); pr("reg->reg", &e_reg_reg); pr("xchg", &e_xchg); pr("remat/const", &e_remat); pr("other", &e_other); pr("critical-edge stubs", &e_stub);
    printf("body reloads:\n");
    pr("all reloads", &rl_total); pr("value already in dst reg", &rl_same); pr("  ... with no call before", &rl_same_nocall); pr("value in another GPR", &rl_other);
    return 0;
}
