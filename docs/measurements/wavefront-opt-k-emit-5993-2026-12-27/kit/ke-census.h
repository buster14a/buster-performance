// Used by the two census patches only. Counters do not run in the measured binaries.
#include <stdio.h>
#include <stdint.h>

#define COUNTERS(X) \
    X(functions) X(ir_rows) X(allocas) X(fixed_allocas) X(overaligned) X(checked_rows) X(calls) X(pool_rows) \
    X(blocks) X(functions_without_moves) X(one_pred) X(one_pred_phi) X(walked) X(walked_to_phi) X(matches) X(matches_with_moves) \
    X(indirect_rows) X(param_scans) X(pmops) X(special) X(large) X(stack_args) X(outgoing_copy) X(wide) X(va_start) X(pair) \
    X(sizing_groups) X(stack_lanes) X(copy_groups) X(copy_cycles) X(args) X(arg_rows) X(jcc) X(either_critical) X(both_critical) \
    X(edge_requests) X(empty_edges) X(edge_ops) X(streams) X(empty_streams) X(single_streams) X(vector_stores) X(rows_loaded) \
    X(expand_calls) X(final_ops) X(labels) X(label_cap) X(op_cap) X(stubs) X(tables) X(refused)

#define FIELD(x) uint64_t x;
static struct
{
    COUNTERS(FIELD)
    uint64_t plain[5], pending[65], op[256];
} census;
#undef FIELD

// Look at the inputs separately from counting the visits in the real loops.
static void census_function(const WfEmit* e, const uint8_t* special)
{
    const WfOptFunc* const fn = e->fn;
    const WfOptB2FuncOut* const b2 = e->b2;
    census.functions += 1u;
    census.ir_rows += fn->inst_count;
    census.blocks += b2->rpo_count;
    census.functions_without_moves += b2->edge_mop_count == 0u;
    census.pool_rows += fn->const_pool_count != 0u ? fn->inst_count : 0u;
    for (uint32_t t = 0u; t < fn->inst_count; t += 1u)
    {
        const WfOptInst* const ins = fn->insts + t;
        if (ins->op == WF_IR_OP_ALLOCA)
        {
            census.allocas += 1u;
            if (ins->op0 == BUSTER_WF_IR_VAL_NONE)
            {
                census.fixed_allocas += 1u;
                census.overaligned += wf_ir_aux_hi(fn->aux[t].imm_u64) > 16u;
            }
        }
        census.calls += ins->op == WF_IR_OP_CALL || ins->op == WF_IR_OP_CALL_IND;
    }
    for (uint32_t r = 0u; r < b2->rpo_count; r += 1u)
    {
        const WfOptBlock* const b = fn->blocks + b2->layout[r];
        census.one_pred += b->pred_count == 1u;
        census.one_pred_phi += b->pred_count == 1u && b->phi_count != 0u;
    }
    census.pmops += b2->pmop_count;
    for (uint32_t i = 0u; i < b2->pmop_count; i += 1u)
    {
        const WfOptPhysMop* const m = b2->pmops + i;
        census.special += special[m->op & 127u] != 0u;
        census.large += m->op == WF_MOP2_WIDE || m->op == WF_MOP2_VA_ARG || m->op == WF_MOP2_COPY || m->op == WF_MOP2_FILL;
        census.stack_args += m->op == WF_MOP2_STK_ARG;
        census.outgoing_copy += (m->op == WF_MOP2_COPY || m->op == WF_MOP2_MEMCPY) && (m->cc_scale & BUSTER_WF_B2_OUTGOING) != 0u;
        census.wide += m->op == WF_MOP2_WIDE;
        census.va_start += m->op == WF_MOP2_VA_START;
        census.pair += m->op == WF_MOP2_PARAM_IN && m->width == 16u;
    }
    census.final_ops += e->op_count;
    census.labels += e->label_count;
    census.label_cap += e->label_cap;
    census.op_cap += e->op_cap;
    census.stubs += e->stub_count;
    census.tables += e->out->table_count;
    census.refused += e->refused != NULL;
}

static void census_bins(const char* name, const uint64_t* bins, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (bins[i] != 0u)
        {
            fprintf(stderr, "%s.%u\t%lu\n", name, i, (unsigned long)bins[i]);
        }
    }
}

static void census_end(void)
{
#define SHOW(x) fprintf(stderr, #x "\t%lu\n", (unsigned long)census.x);
    COUNTERS(SHOW)
#undef SHOW
    census_bins("plain", census.plain, 5u);
    census_bins("pending", census.pending, 65u);
    census_bins("expand", census.op, 256u);
}
#undef COUNTERS
