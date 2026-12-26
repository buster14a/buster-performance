#include "pmu.h"

static bool b1_build_unit(WfEngine*, WfOptModule*, WfOptSsaBuilder*, WfB1Stats*);
static WfEngine b1_eng;

// Validation is outside the PMU region. Restore a row view solely for the
// unmodified verifier and WFIRBIN1 writer. Compare that dump with stock too.
static void verify_columns(WfOptModule* mod)
{
    size_t rows = 0, padded = 0;
    for (uint32_t fi = 0; fi < mod->func_count; ++fi) {
        WfOptFunc* f = &mod->funcs[fi];
        WfOptSoAFunc* s = &cols.funcs[fi];
        if (s->base_fn != f || s->block_count != f->block_count || s->inst_count != f->inst_count) abort();
        if (mode == DIRECT) {
            if (f->insts || f->aux) abort();
            restore_rows(mod, fi);
        }
        rows += s->inst_count;
        padded += s->inst_pad;
    }
    WfOptSoAModule ref;
    if (!wf_b2_soa_build_from_mod(mod, &ref, 64u << 20)) abort();
    for (uint32_t fi = 0; fi < mod->func_count; ++fi) {
        WfOptSoAFunc* s = &cols.funcs[fi];
        WfOptSoAFunc* r = &ref.funcs[fi];
        if (s->inst_pad != r->inst_pad) abort();
#define CHECK(field) if (((uintptr_t)s->field & 63) || memcmp(s->field, r->field, r->inst_pad * sizeof(*r->field))) abort()
        CHECK(op); CHECK(ty); CHECK(flags); CHECK(op0); CHECK(op1); CHECK(op2);
        CHECK(imm_u64); CHECK(alias_id); CHECK(meta);
#undef CHECK
    }
    wf_b2_soa_destroy(&ref);
    printf("columns ok arm=%d funcs=%u rows=%zu padded=%zu routes=%u,%u,%u,%u\n",
           mode, mod->func_count, rows, padded, path_rows[0], path_rows[1], path_rows[2], path_rows[3]);
}

static __attribute__((noinline)) bool boundary(WfOptModule* mod, WfOptSsaBuilder* ssa, WfB1Stats* stats)
{
    mode = atoi(getenv("ARM"));
    pmu_start();
    if (mode >= EARLY) begin_columns(mod);
    if (!b1_build_unit(&b1_eng, mod, ssa, stats)) abort();
    struct counts b1 = pmu_read(false);
    if (mode == STOCK) {
        if (!wf_b2_soa_build_from_mod(mod, &cols, 64u << 20)) abort();
    } else {
        if (mode == POST) {
            begin_columns(mod);
            for (uint32_t i = 0; i < mod->func_count; ++i)
                publish(i, &mod->funcs[i], NULL, 0, 0, 0);
        }
        cols.func_count = mod->func_count;
    }
    struct counts total = pmu_read(true);
    pmu_print("producer", b1);
    pmu_print("total", total);
    printf("arena mod=%zu cols=%zu\n", mod->arena.used, cols.arena.used);
    verify_columns(mod);
    wf_b2_soa_destroy(&cols);
    return true;
}
