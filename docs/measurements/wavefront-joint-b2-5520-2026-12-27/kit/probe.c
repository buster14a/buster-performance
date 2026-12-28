// Single-process differential experiment. Neither the checker nor K-Emit is modified.
#define main buster_b2_main
#include <tests/compiler/opt/b2.c>
#undef main
#undef wf_b2_soa_run_func

#define BUSTER_TEST_ARENA (512u * 1024u * 1024u)

typedef struct Fixture Fixture;
struct Fixture
{
    WfOptModule mod;
    WfOptSoAModule columns;
    WfOptB2Work dry;
    WfOptB2Work recorded;
    WfOptIrArena scratch;
};

static bool read_fixture(Fixture* f, const char* path)
{
    size_t size = 0u;
    uint8_t* bytes = b2_read_file(path, &size);
    char why[160] = "input or allocation";
    bool ok = bytes && wf_opt_mod_init_ex(&f->mod, BUSTER_TEST_ARENA, 65536u, 16384u, 131072u, 4u * 1024u * 1024u,
                                          32u * 1024u * 1024u, 131072u) &&
              wf_opt_load_bin(bytes, size, &f->mod, why, sizeof(why)) &&
              wf_b2_soa_build_from_mod(&f->mod, &f->columns, BUSTER_TEST_ARENA) &&
              wf_b2_work_init(&f->dry, BUSTER_TEST_ARENA) && wf_b2_work_init(&f->recorded, BUSTER_TEST_ARENA) &&
              wf_opt_ir_arena_init(&f->scratch, BUSTER_TEST_ARENA);
    free(bytes);
    if (!ok)
    {
        fprintf(stderr, "%s: %s\n", path, why);
    }
    f->dry.syms = f->mod.syms;
    f->recorded.syms = f->mod.syms;
    return ok;
}

static void close_fixture(Fixture* f)
{
    wf_opt_ir_arena_destroy(&f->scratch);
    wf_b2_work_destroy(&f->recorded);
    wf_b2_work_destroy(&f->dry);
    wf_b2_soa_destroy(&f->columns);
    wf_opt_mod_destroy(&f->mod);
}

static uint64_t fixture_crc(Fixture* f)
{
    const WfOptIrArena* ir = &f->mod.arena;
    const WfOptIrArena* soa = &f->columns.arena;
    return ((uint64_t)wf_opt_crc32c(ir->base, ir->used) << 32) | wf_opt_crc32c(soa->base, soa->used);
}

static bool lower_one(Fixture* f, uint32_t i, bool main_arm, bool record, WfOptB2FuncOut* out)
{
    WfOptB2Work* work = record ? &f->recorded : &f->dry;
    const WfOptSoAFunc* sf = f->columns.funcs + i;
    return main_arm ? wf_b2_soa_run_func(work, sf, i, WF_B2_K_ALL, record, out)
                    : joint_run(work, sf, i, WF_B2_K_ALL, record, out);
}

static bool equal_code(const WfOptFunc* fn, const WfOptB2FuncOut* x, const WfOptB2FuncOut* y)
{
    bool same = x->rpo_count == y->rpo_count && x->frame_bytes == y->frame_bytes && x->static_alloca_bytes == y->static_alloca_bytes &&
                x->callee_saved_mask == y->callee_saved_mask && x->spill_slot_count == y->spill_slot_count &&
                x->scratch_slot == y->scratch_slot && x->wide_slot_first == y->wide_slot_first && x->wide_slot_count == y->wide_slot_count &&
                x->wide_bytes == y->wide_bytes && x->has_masks == y->has_masks &&
                memcmp(x->layout, y->layout, (size_t)x->rpo_count * sizeof(uint32_t)) == 0 &&
                b2_edge_stream_eq(x->pmops, x->pmop_count, y->pmops, y->pmop_count) &&
                b2_edge_stream_eq(x->edge_mops, x->edge_mop_count, y->edge_mops, y->edge_mop_count);
    for (uint32_t r = 0u; r < x->rpo_count && same; r += 1u)
    {
        const uint32_t b = x->rpo_order[r];
        same = b == y->rpo_order[r] && x->bb_pmop_cnt[b] == y->bb_pmop_cnt[b] && x->bb_pmop_off[b] == y->bb_pmop_off[b];
        for (uint32_t s = 0u; s < fn->blocks[b].succ_count && same; s += 1u)
        {
            const uint32_t e = fn->blocks[b].succ_off + s;
            same = x->edge_mop_cnt[e] == y->edge_mop_cnt[e] && (!x->edge_mop_cnt[e] || x->edge_mop_off[e] == y->edge_mop_off[e]);
        }
    }
    return same;
}

typedef struct Bytes Bytes;
struct Bytes
{
    uint32_t code;
    uint32_t constants;
    uint32_t rows;
    uint32_t crc;
    const char* why;
};

// Use the real object path's emitter and encoder at a common starting offset. Includes
// sized branches, stubs, frame, ABI shuffles and tables. Literal data is listed separately.
static bool encode_one(Fixture* f, uint32_t i, WfOptB2FuncOut* out, Bytes* bytes)
{
    WfOptIrArena* ar = &f->dry.arena;
    const WfOptFunc* fn = f->mod.funcs + i;
    WfOptEmitOut emit;
    bool ok = wf_opt_emit_func(ar, &f->mod, fn, out, f->dry.isa, false, &emit);
    if (!ok)
    {
        bytes->why = emit.refused;
        ok = bytes->why != NULL;
    }
    else
    {
        WfOptEncWork enc;
        const size_t cap = 15u * (size_t)emit.op_count + 128u;
        uint8_t* text = wf_opt_ir_arena_alloc(ar, cap, 64u);
        WfOptEncReloc* reloc = wf_opt_ir_arena_alloc(ar, ((size_t)emit.op_count + 1u) * sizeof(WfOptEncReloc), 64u);
        ok = text && reloc && cap <= UINT32_MAX && wf_opt_enc_work_init(&enc, ar, emit.op_count);
        if (ok)
        {
            const WfOptEncJob job = {
                .ops = emit.ops,
                .op_count = emit.op_count,
                .label_count = emit.label_count,
                .label_op = emit.label_op,
                .label_off = emit.table_count ? emit.label_op : NULL,
                .out = text,
                .out_cap = (uint32_t)cap,
                .text_base = 0u,
                .relocs = reloc,
                .reloc_cap = emit.op_count + 1u,
                .isa = BUSTER_WF_ISA_MASK_ZNVER5,
            };
            const WfOptEncResult r = wf_opt_enc_job(&job, &enc);
            ok = r.status == WF_ENC_OK;
            if (ok)
            {
                if (emit.table_count)
                {
                    wf_opt_emit_tables(&emit, emit.label_op, text);
                }
                bytes->code = r.bytes;
                bytes->constants = 16u * emit.const_count;
                bytes->rows = emit.op_count;
                bytes->crc = wf_opt_crc32c(text, r.bytes);
            }
            else
            {
                fprintf(stderr, "encoding %u failed at %u (%u)\n", i, r.fail_op, (unsigned)r.status);
            }
        }
    }
    return ok;
}

#ifdef BUSTER_JOINT_STATS
static void census_row(Fixture* f, uint32_t i, bool main_arm, const WfOptB2FuncOut* out,
                       const WfOptB2Stats* s, const Bytes* bytes, size_t arena)
{
    const WfOptFunc* fn = f->mod.funcs + i;
    const WfOptSymbol* sym = f->mod.syms + fn->sym_id;
    uint32_t stores = 0u;
    uint32_t loads = 0u;
    uint32_t args = 0u;
    uint32_t params = 0u;
    uint32_t jumps = 0u;
    uint32_t moves = 0u;
    for (uint32_t k = 0u; k < out->pmop_count; k += 1u)
    {
        const WfOptPhysMop m = out->pmops[k];
        const WfOptPhysCert c = out->pcerts[k];
        const bool spill = c.slot != BUSTER_WF_B2_SLOT_NONE;
        const bool edge = (m.flags & BUSTER_WF_PMOP_F_EDGE_MOVE) != 0u;
        stores += !edge && m.op == WF_MOP2_SPILL_STORE;
        loads += !edge && m.op == WF_MOP2_RELOAD_LOAD;
        moves += !edge && m.op == WF_MOP2_MOV_RR && c.vmop == UINT32_MAX;
        args += spill && m.op == WF_MOP2_ARG_MOV;
        params += spill && m.op == WF_MOP2_PARAM_IN;
        jumps += spill && (m.op == WF_MOP2_CALL_IND || m.op == WF_MOP2_JMP_IND || m.op == WF_MOP2_JMP_TABLE);
    }
    printf("%u\t%.*s\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%u\t%u\t%u\t%u\t%u\t%u",
           i, (int)sym->name_len, f->mod.str_pool + sym->name_off, main_arm ? "main" : joint_stats.declined ? "excluded" : "joint",
           s->ir_insts, s->ir_live_insts, s->ir_folded_insts, s->pmops, s->edge_mops, s->crit_edge_stubs,
           s->spill_stores, s->reload_loads, s->folded_spill_mem, s->total_spill_slots,
           s->weighted_mops, s->weighted_spills, s->weighted_spill_mem, s->fo_weighted_mops, s->fo_weighted_spills, s->fo_weighted_spill_mem,
           stores, loads, args, params, jumps, moves);
    printf("\t%u\t%u\t%u\t%u\t%u\t%08x\t%016lx\t%zu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%s\n",
           out->frame_bytes, wf_b2_pushes(out->callee_saved_mask), bytes->code, bytes->constants, bytes->rows, bytes->crc,
           b2_hash_pmops(out), arena, joint_stats.regions, joint_stats.cuts, joint_stats.back, joint_stats.edges, joint_stats.moved,
           joint_stats.evicted, joint_stats.preserved, joint_stats.swaps, joint_stats.lea, joint_stats.crushed, joint_stats.tied,
           bytes->why ? bytes->why : "ok");
}

static bool check_one(Fixture* f, uint32_t i, bool main_arm)
{
    const WfOptFunc* fn = f->mod.funcs + i;
    WfOptB2FuncOut dry;
    WfOptB2FuncOut out;
    WfOptB2VerifyErr err = { .ok = true };
    const bool made = lower_one(f, i, main_arm, false, &dry);
    const size_t arena = f->dry.arena.used;
    memset(&joint_stats, 0, sizeof(joint_stats));
    bool ok = made && lower_one(f, i, main_arm, true, &out) && equal_code(fn, &dry, &out);
    if (!ok)
    {
        fprintf(stderr, "lowering or certificate disagreement %u (main %d)\n", i, main_arm);
    }
    else
    {
        ok = wf_b2_verify_live_dce(&f->scratch, fn, i, &out, &err) &&
             wf_b2_verify_match(&f->scratch, fn, i, &out, &err) &&
             wf_b2_verify_ra(&f->scratch, fn, i, &out, &err);
        if (!ok)
        {
            fprintf(stderr, "%s %u block %u item %u: %s\n", err.stage, i, err.bb_idx, err.item_idx, err.msg);
        }
    }
    if (ok)
    {
        WfOptB2Stats s = { 0 };
        wf_b2_accum_stats(&f->scratch, fn, &out, &s);
        Bytes bytes = { 0 };
        ok = s.funcs == 1u && encode_one(f, i, &dry, &bytes);
        if (ok)
        {
            census_row(f, i, main_arm, &out, &s, &bytes, arena);
        }
    }
    return ok;
}

static bool census(Fixture* f)
{
    bool ok = true;
    const uint64_t before = fixture_crc(f);
    puts("id\tname\tarm\tir\tlive\tfolded\tpmops\tedge\tstubs\tstores\tloads\tfold\tslots\tw_ops\tw_spills\tw_fold\tfo_ops\tfo_spills\tfo_fold\tbody_st\tbody_ld\targ\tparam\ttransfer\tmoves\tframe\tpushes\tbytes\tconst\temit\tcode_crc\tpmop_crc\tarena\tregions\tcuts\tback\tedges\trepairs\tsplits\tpreserve\tswaps\tlea\tfold_new\ttied_copies\tstatus");
    for (uint32_t i = 0u; i < f->mod.func_count && ok; i += 1u)
    {
        ok = check_one(f, i, true) && check_one(f, i, false);
    }
    ok = ok && before == fixture_crc(f);
    return ok;
}

int main(int argc, char** argv)
{
    Fixture f = { 0 };
    const bool ok = argc == 2 && read_fixture(&f, argv[1]) && census(&f);
    close_fixture(&f);
    return ok ? 0 : 1;
}
#else
#include <replay.h>
#endif
