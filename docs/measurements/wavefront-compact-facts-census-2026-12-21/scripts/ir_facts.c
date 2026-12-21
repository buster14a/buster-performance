// One-off census for the compact-facts record: what a consumer of an SSA value has to know about
// the value's producer in the optimizing path's IR (WFIRBIN1 dumps of wf_opt_b1_test).
//
//   clang -O2 -std=c17 <gates' flags> -Isrc -Itools/wavefront ir_facts.c -o ir_facts
//   ir_facts DUMP.wfir > DUMP.ir_facts.tsv
//
// It reads the rows only; it runs none of B2's kernels. The fold tests below restate the
// conditions K-Match (c_wavefront_opt_b2_soa.c) checks, so that each can be counted by the
// facts it needs: the producer's opcode class, its constant's range, whether it has one use,
// whether that use is in the producer's block, and whether a memory barrier lies between.
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <buster/compiler/c_wavefront_opt_b2.h>
#include <buster/compiler/c_wavefront_opt_b2_soa.c>

enum
{
    DIST_BUCKETS = 12,
    USE_BUCKETS = 6,
    CLASS_COUNT = 14,
    EDGE_KINDS = 8,
};

static const char* const class_names[CLASS_COUNT] = {
    "ICONST_i8", "ICONST_i32", "ICONST_wide", "FCONST", "SYMADDR", "ALLOCA_static", "UNDEF_BLOCKADDR",
    "PARAM", "PHI", "LOAD", "PTRADD", "ICMP_FCMP", "CAST", "OTHER_COMPUTE",
};

static const char* const edge_kind_names[EDGE_KINDS] = {
    "leaf_imm32", "leaf_imm_wide_or_fp", "leaf_sym", "leaf_frame", "tree_same_bb_single_use",
    "local_multi_use", "cross_block", "phi_arg",
};

typedef struct Census Census;
struct Census
{
    uint64_t fns;
    uint64_t rows;
    uint64_t blocks;
    uint64_t value_rows;
    uint64_t edges;
    uint64_t edges_std;
    uint64_t edges_phi;
    uint64_t edges_call;
    uint64_t dist_same[DIST_BUCKETS];
    uint64_t dist_cross[DIST_BUCKETS];
    uint64_t dist_backward;
    uint64_t use_hist[USE_BUCKETS];
    uint64_t use_hist_leaf[USE_BUCKETS];
    uint64_t edge_class[CLASS_COUNT];
    uint64_t def_class[CLASS_COUNT];
    uint64_t edge_kind[EDGE_KINDS];
    uint64_t op_rows[WF_IR_OP_COUNT];
    uint64_t op_imm_nonzero[WF_IR_OP_COUNT];
    uint64_t op_alias_nonzero[WF_IR_OP_COUNT];
    uint64_t op_meta_nonzero[WF_IR_OP_COUNT];
    uint64_t op_flags_nonzero[WF_IR_OP_COUNT];
    uint64_t flags_bits[16];
    // Fold census (K-Match's questions).
    uint64_t mem_ops;
    uint64_t addr_plain;
    uint64_t addr_base_disp;
    uint64_t addr_frame;
    uint64_t addr_rip;
    uint64_t addr_indexed;
    uint64_t addr_ptradd_shared;
    uint64_t alu_rows;
    uint64_t alu_imm;
    uint64_t alu_load_fold;
    uint64_t alu_load_candidate_blocked_uses;
    uint64_t alu_load_candidate_blocked_bb;
    uint64_t alu_load_candidate_blocked_bar;
    uint64_t condbr_rows;
    uint64_t condbr_icmp_fused;
    uint64_t condbr_icmp_shared;
    uint64_t condbr_icmp_other_bb;
    uint64_t condbr_other;
    uint64_t icmp_imm;
    uint64_t store_rows;
    uint64_t store_imm;
    uint64_t ext_rows;
    uint64_t ext_load_fold;
    uint64_t producer_reads_current;
    uint64_t producer_reads_fact;
    uint64_t rows_fit8;
    uint64_t rows_fit16;
    uint64_t rows_need32;
    uint64_t rows_need_aux;
    uint64_t operand_rel8;
    uint64_t operand_rel16;
    uint64_t operand_rel_wide;
    uint64_t iconst_rows;
    uint64_t iconst_fit_i29;
    uint64_t iconst_fit_i16;
    uint64_t max_fn_rows;
    uint64_t rows_in_fns_over_65535;
};

static uint32_t dist_bucket(uint32_t d)
{
    uint32_t b = 0u;
    static const uint32_t limits[DIST_BUCKETS - 1] = {1u, 2u, 4u, 8u, 16u, 32u, 64u, 128u, 256u, 1024u, 65536u};
    while (b < DIST_BUCKETS - 1u && d > limits[b])
    {
        b += 1u;
    }
    return b;
}

static const char* const dist_names[DIST_BUCKETS] = {
    "1", "2", "3-4", "5-8", "9-16", "17-32", "33-64", "65-128", "129-256", "257-1024", "1025-65536", ">65536",
};

static uint32_t use_bucket(uint32_t n)
{
    return n >= 5u ? 5u : n;
}

static uint32_t classify(const WfOptFunc* fn, uint32_t v)
{
    uint32_t c = 13u;
    const uint8_t op = fn->insts[v].op;
    if (op == WF_IR_OP_ICONST)
    {
        const uint64_t u = fn->aux[v].imm_u64;
        c = !wf_b2_fits_i32(u) ? 2u : (wf_b2_fits_i8((int32_t)(int64_t)u) ? 0u : 1u);
    }
    else if (op == WF_IR_OP_FCONST)
    {
        c = 3u;
    }
    else if (op == WF_IR_OP_SYMADDR)
    {
        c = 4u;
    }
    else if (op == WF_IR_OP_ALLOCA && fn->insts[v].op0 == BUSTER_WF_IR_VAL_NONE)
    {
        c = 5u;
    }
    else if (op == WF_IR_OP_UNDEF || op == WF_IR_OP_BLOCKADDR)
    {
        c = 6u;
    }
    else if (op == WF_IR_OP_PARAM)
    {
        c = 7u;
    }
    else if (op == WF_IR_OP_PHI || op == WF_IR_OP_PHI2)
    {
        c = 8u;
    }
    else if (op == WF_IR_OP_LOAD)
    {
        c = 9u;
    }
    else if (op == WF_IR_OP_PTRADD)
    {
        c = 10u;
    }
    else if (op == WF_IR_OP_ICMP || op == WF_IR_OP_FCMP)
    {
        c = 11u;
    }
    else if (op >= WF_IR_OP_TRUNC && op <= WF_IR_OP_BITCAST)
    {
        c = 12u;
    }
    return c;
}

typedef struct FnCtx FnCtx;
struct FnCtx
{
    const WfOptFunc* fn;
    uint32_t* use_cnt;
    uint32_t* inst_bb;
    uint32_t* bar_prefix;
};

static void count_edge(Census* cs, const FnCtx* fc, uint32_t use_i, uint32_t v, uint32_t kind)
{
    const WfOptFunc* const fn = fc->fn;
    if (v < fn->inst_count)
    {
        cs->edges += 1u;
        cs->edges_std += kind == 0u ? 1u : 0u;
        cs->edges_phi += kind == 1u ? 1u : 0u;
        cs->edges_call += kind == 2u ? 1u : 0u;
        const bool same = fc->inst_bb[v] == fc->inst_bb[use_i];
        if (v >= use_i)
        {
            cs->dist_backward += 1u;
        }
        else
        {
            const uint32_t b = dist_bucket(use_i - v);
            cs->dist_same[b] += same ? 1u : 0u;
            cs->dist_cross[b] += same ? 0u : 1u;
            const uint32_t d = use_i - v;
            cs->operand_rel8 += d < 256u ? 1u : 0u;
            cs->operand_rel16 += (d >= 256u && d < 65536u) ? 1u : 0u;
            cs->operand_rel_wide += d >= 65536u ? 1u : 0u;
        }
        const uint32_t c = classify(fn, v);
        cs->edge_class[c] += 1u;
        uint32_t ek = 6u;
        if (kind == 1u)
        {
            ek = 7u;
        }
        else if (c <= 1u)
        {
            ek = 0u;
        }
        else if (c == 2u || c == 3u || c == 6u)
        {
            ek = 1u;
        }
        else if (c == 4u)
        {
            ek = 2u;
        }
        else if (c == 5u)
        {
            ek = 3u;
        }
        else if (same && v < use_i)
        {
            ek = fc->use_cnt[v] == 1u ? 4u : 5u;
        }
        cs->edge_kind[ek] += 1u;
    }
}

static void for_each_use(Census* cs, const FnCtx* fc, uint32_t i, bool count_only)
{
    const WfOptFunc* const fn = fc->fn;
    const WfOptInst* const in = &fn->insts[i];
    const uint8_t uses = in->op < 128u ? wf_b2_soa_op_uses[in->op] : 0u;
    const uint32_t ops[3] = {in->op0, in->op1, in->op2};
    const uint32_t ni = fn->inst_count;
    if ((uses & 0x08u) == 0u)
    {
        for (uint32_t k = 0u; k < 3u; k += 1u)
        {
            if ((uses & (1u << k)) != 0u && ops[k] < ni)
            {
                if (count_only)
                {
                    fc->use_cnt[ops[k]] += 1u;
                }
                else
                {
                    count_edge(cs, fc, i, ops[k], 0u);
                }
            }
        }
    }
    else if (in->op == WF_IR_OP_PHI2)
    {
        for (uint32_t k = 0u; k < 2u; k += 1u)
        {
            if (ops[k] < ni)
            {
                if (count_only)
                {
                    fc->use_cnt[ops[k]] += 1u;
                }
                else
                {
                    count_edge(cs, fc, i, ops[k], 1u);
                }
            }
        }
    }
    else
    {
        const bool is_phi = in->op == WF_IR_OP_PHI;
        if (in->op == WF_IR_OP_CALL_IND && in->op0 < ni)
        {
            if (count_only)
            {
                fc->use_cnt[in->op0] += 1u;
            }
            else
            {
                count_edge(cs, fc, i, in->op0, 2u);
            }
        }
        const uint32_t off = wf_ir_aux_lo(fn->aux[i].imm_u64);
        const uint32_t cnt = wf_ir_aux_hi(fn->aux[i].imm_u64);
        const uint32_t* const list = is_phi ? fn->phi_args : fn->call_args;
        const uint32_t list_n = is_phi ? fn->phi_arg_count : fn->call_arg_count;
        for (uint32_t a = 0u; a < cnt && off + a < list_n; a += 1u)
        {
            const uint32_t v = list[off + a];
            if (v < ni)
            {
                if (count_only)
                {
                    fc->use_cnt[v] += 1u;
                }
                else
                {
                    count_edge(cs, fc, i, v, is_phi ? 1u : 2u);
                }
            }
        }
    }
}

static bool is_imm32(const WfOptFunc* fn, uint32_t v)
{
    return v < fn->inst_count && fn->insts[v].op == WF_IR_OP_ICONST && wf_b2_fits_i32(fn->aux[v].imm_u64);
}

static bool local_single(const FnCtx* fc, uint32_t v, uint32_t use_i)
{
    return v < use_i && fc->use_cnt[v] == 1u && fc->inst_bb[v] == fc->inst_bb[use_i];
}

static bool no_bar_between(const FnCtx* fc, uint32_t lo, uint32_t hi)
{
    return fc->bar_prefix[hi] == fc->bar_prefix[lo];
}

// Returns 0 not a candidate, 1 foldable, 2 blocked by uses, 3 by block, 4 by barrier.
static uint32_t load_fold_state(const FnCtx* fc, uint32_t v, uint32_t use_i)
{
    uint32_t st = 0u;
    const WfOptFunc* const fn = fc->fn;
    if (v < fn->inst_count && fn->insts[v].op == WF_IR_OP_LOAD && (fn->insts[v].flags & BUSTER_WF_IR_F_VOLATILE) == 0u)
    {
        if (fc->use_cnt[v] != 1u)
        {
            st = 2u;
        }
        else if (fc->inst_bb[v] != fc->inst_bb[use_i] || v >= use_i)
        {
            st = 3u;
        }
        else if (!no_bar_between(fc, v + 1u, use_i))
        {
            st = 4u;
        }
        else
        {
            st = 1u;
        }
    }
    return st;
}

static void census_addr(Census* cs, const FnCtx* fc, uint32_t use_i, uint32_t ptr_v)
{
    const WfOptFunc* const fn = fc->fn;
    cs->mem_ops += 1u;
    // K-Match today: op[ptr], use_cnt[ptr], inst_bb[ptr] (three columns of the producer's row).
    cs->producer_reads_current += 3u;
    cs->producer_reads_fact += 1u;
    if (ptr_v < fn->inst_count)
    {
        const WfOptInst* const p = &fn->insts[ptr_v];
        if (p->op == WF_IR_OP_PTRADD)
        {
            if (local_single(fc, ptr_v, use_i))
            {
                // op0[ptr], op1[ptr], op[p0], op[p1], imm[p1], use_cnt[p1].
                cs->producer_reads_current += 6u;
                // Fact design: op0[ptr], op1[ptr] (or the disp carried in the PTRADD's own fact word) + fact[p0].
                cs->producer_reads_fact += 3u;
                if (is_imm32(fn, p->op1))
                {
                    const uint8_t op0 = p->op0 < fn->inst_count ? fn->insts[p->op0].op : 0u;
                    if (op0 == WF_IR_OP_ALLOCA && fn->insts[p->op0].op0 == BUSTER_WF_IR_VAL_NONE)
                    {
                        cs->addr_frame += 1u;
                    }
                    else if (op0 == WF_IR_OP_SYMADDR)
                    {
                        cs->addr_rip += 1u;
                    }
                    else if (op0 == WF_IR_OP_PTRADD && local_single(fc, p->op0, ptr_v))
                    {
                        cs->addr_indexed += 1u;
                    }
                    else
                    {
                        cs->addr_base_disp += 1u;
                    }
                }
                else
                {
                    cs->addr_indexed += 1u;
                }
            }
            else
            {
                cs->addr_ptradd_shared += 1u;
                cs->addr_plain += 1u;
            }
        }
        else if (p->op == WF_IR_OP_ALLOCA && p->op0 == BUSTER_WF_IR_VAL_NONE)
        {
            cs->addr_frame += 1u;
        }
        else if (p->op == WF_IR_OP_SYMADDR)
        {
            cs->addr_rip += 1u;
        }
        else
        {
            cs->addr_plain += 1u;
        }
    }
}

static void census_fn(Census* cs, const WfOptFunc* fn)
{
    const uint32_t ni = fn->inst_count;
    FnCtx fc;
    fc.fn = fn;
    fc.use_cnt = (uint32_t*)calloc((size_t)ni + 1u, sizeof(uint32_t));
    fc.inst_bb = (uint32_t*)calloc((size_t)ni + 1u, sizeof(uint32_t));
    fc.bar_prefix = (uint32_t*)calloc((size_t)ni + 2u, sizeof(uint32_t));
    if (fc.use_cnt != NULL && fc.inst_bb != NULL && fc.bar_prefix != NULL)
    {
        cs->fns += 1u;
        cs->rows += ni;
        cs->max_fn_rows = ni > cs->max_fn_rows ? ni : cs->max_fn_rows;
        cs->rows_in_fns_over_65535 += ni > 65535u ? ni : 0u;
        cs->blocks += fn->block_count;
        for (uint32_t b = 0u; b < fn->block_count; b += 1u)
        {
            const WfOptBlock* const blk = &fn->blocks[b];
            for (uint32_t k = 0u; k < blk->inst_count && blk->inst_off + k < ni; k += 1u)
            {
                fc.inst_bb[blk->inst_off + k] = b;
            }
        }
        for (uint32_t i = 0u; i < ni; i += 1u)
        {
            fc.bar_prefix[i + 1u] =
                fc.bar_prefix[i] + (wf_b2_ir_is_mem_barrier(fn->insts[i].op, fn->insts[i].flags) ? 1u : 0u);
            for_each_use(cs, &fc, i, true);
        }
        for (uint32_t i = 0u; i < ni; i += 1u)
        {
            const WfOptInst* const in = &fn->insts[i];
            const WfOptInstAux* const ax = &fn->aux[i];
            const uint8_t op = in->op;
            for_each_use(cs, &fc, i, false);
            if (op == WF_IR_OP_ICONST)
            {
                const int64_t sv = (int64_t)ax->imm_u64;
                cs->iconst_rows += 1u;
                cs->iconst_fit_i29 += (sv >= -(INT64_C(1) << 28) && sv < (INT64_C(1) << 28)) ? 1u : 0u;
                cs->iconst_fit_i16 += (sv >= -32768 && sv <= 32767) ? 1u : 0u;
            }
            if (op < WF_IR_OP_COUNT)
            {
                cs->op_rows[op] += 1u;
                cs->op_imm_nonzero[op] += ax->imm_u64 != 0u ? 1u : 0u;
                cs->op_alias_nonzero[op] += ax->alias_id != 0u ? 1u : 0u;
                cs->op_meta_nonzero[op] += ax->meta != 0u ? 1u : 0u;
                cs->op_flags_nonzero[op] += in->flags != 0u ? 1u : 0u;
            }
            for (uint32_t k = 0u; k < 16u; k += 1u)
            {
                cs->flags_bits[k] += (in->flags >> k) & 1u;
            }
            if (in->ty != WF_IR_TY_VOID)
            {
                cs->value_rows += 1u;
                const uint32_t c = classify(fn, i);
                cs->def_class[c] += 1u;
                if (c <= 6u)
                {
                    cs->use_hist_leaf[use_bucket(fc.use_cnt[i])] += 1u;
                }
                else
                {
                    cs->use_hist[use_bucket(fc.use_cnt[i])] += 1u;
                }
            }
            // Row-width census: how wide the row's operand references and payload have to be.
            {
                const uint8_t uses = op < 128u ? wf_b2_soa_op_uses[op] : 0u;
                const uint32_t ops[3] = {in->op0, in->op1, in->op2};
                uint32_t max_d = 0u;
                bool backward = false;
                for (uint32_t k = 0u; k < 3u; k += 1u)
                {
                    if ((uses & 0x08u) == 0u && (uses & (1u << k)) != 0u && ops[k] < ni)
                    {
                        backward = backward || ops[k] >= i;
                        const uint32_t d = ops[k] < i ? i - ops[k] : 0u;
                        max_d = d > max_d ? d : max_d;
                    }
                }
                const bool wide_payload = (uses & 0x08u) != 0u || backward ||
                                          (ax->imm_u64 != 0u && !wf_b2_fits_i32(ax->imm_u64)) || ax->alias_id != 0u;
                if (wide_payload)
                {
                    cs->rows_need_aux += 1u;
                }
                else if (max_d < 256u)
                {
                    cs->rows_fit8 += 1u;
                }
                else if (max_d < 65536u)
                {
                    cs->rows_fit16 += 1u;
                }
                else
                {
                    cs->rows_need32 += 1u;
                }
            }
            // K-Match's questions about producers.
            if (op == WF_IR_OP_LOAD)
            {
                census_addr(cs, &fc, i, in->op0);
            }
            else if (op == WF_IR_OP_STORE)
            {
                cs->store_rows += 1u;
                census_addr(cs, &fc, i, in->op0);
                cs->producer_reads_current += 2u;
                cs->producer_reads_fact += 1u;
                cs->store_imm += is_imm32(fn, in->op1) ? 1u : 0u;
            }
            else if (op == WF_IR_OP_ADD || op == WF_IR_OP_SUB || op == WF_IR_OP_MUL || op == WF_IR_OP_AND ||
                     op == WF_IR_OP_OR || op == WF_IR_OP_XOR || op == WF_IR_OP_SHL || op == WF_IR_OP_LSHR ||
                     op == WF_IR_OP_ASHR)
            {
                cs->alu_rows += 1u;
                cs->producer_reads_current += 2u;
                cs->producer_reads_fact += 1u;
                if (is_imm32(fn, in->op1))
                {
                    cs->alu_imm += 1u;
                }
                else
                {
                    const uint32_t st = load_fold_state(&fc, in->op1, i);
                    cs->producer_reads_current += st != 0u ? 3u : 1u;
                    cs->alu_load_fold += st == 1u ? 1u : 0u;
                    cs->alu_load_candidate_blocked_uses += st == 2u ? 1u : 0u;
                    cs->alu_load_candidate_blocked_bb += st == 3u ? 1u : 0u;
                    cs->alu_load_candidate_blocked_bar += st == 4u ? 1u : 0u;
                }
            }
            else if (op == WF_IR_OP_ICMP)
            {
                cs->icmp_imm += (is_imm32(fn, in->op1) || is_imm32(fn, in->op0)) ? 1u : 0u;
            }
            else if (op == WF_IR_OP_COND_BR)
            {
                cs->condbr_rows += 1u;
                cs->producer_reads_current += 3u;
                cs->producer_reads_fact += 1u;
                const uint32_t c = in->op0;
                if (c < ni && fn->insts[c].op == WF_IR_OP_ICMP)
                {
                    if (fc.use_cnt[c] != 1u)
                    {
                        cs->condbr_icmp_shared += 1u;
                    }
                    else if (fc.inst_bb[c] != fc.inst_bb[i])
                    {
                        cs->condbr_icmp_other_bb += 1u;
                    }
                    else
                    {
                        cs->condbr_icmp_fused += 1u;
                        // imm[cond], op0[cond], op1[cond], op[ca], op[cb], imm[cb].
                        cs->producer_reads_current += 6u;
                        cs->producer_reads_fact += 4u;
                    }
                }
                else
                {
                    cs->condbr_other += 1u;
                }
            }
            else if (op == WF_IR_OP_ZEXT || op == WF_IR_OP_SEXT || op == WF_IR_OP_FPEXT || op == WF_IR_OP_SITOFP)
            {
                cs->ext_rows += 1u;
                cs->producer_reads_current += 3u;
                cs->producer_reads_fact += 1u;
                cs->ext_load_fold += load_fold_state(&fc, in->op0, i) == 1u ? 1u : 0u;
            }
        }
    }
    free(fc.use_cnt);
    free(fc.inst_bb);
    free(fc.bar_prefix);
}

static uint8_t* read_file(const char* path, size_t* out_len)
{
    uint8_t* buf = NULL;
    *out_len = 0u;
    FILE* const fp = fopen(path, "rb");
    if (fp != NULL)
    {
        if (fseek(fp, 0, SEEK_END) == 0)
        {
            const long sz = ftell(fp);
            if (sz > 0 && fseek(fp, 0, SEEK_SET) == 0)
            {
                buf = (uint8_t*)malloc((size_t)sz);
                if (buf != NULL && fread(buf, 1u, (size_t)sz, fp) == (size_t)sz)
                {
                    *out_len = (size_t)sz;
                }
            }
        }
        fclose(fp);
    }
    return buf;
}

static void row(const char* section, const char* key, uint64_t n, uint64_t denom)
{
    printf("%s\t%s\t%llu\t%.2f\n", section, key, (unsigned long long)n, denom != 0u ? 100.0 * (double)n / (double)denom : 0.0);
}

int main(int argc, char** argv)
{
    int rc = 1;
    size_t len = 0u;
    uint8_t* const buf = argc == 2 ? read_file(argv[1], &len) : NULL;
    static WfOptModule mod;
    static Census cs;
    if (buf != NULL && len != 0u &&
        wf_opt_mod_init_ex(&mod, 2048u * 1024u * 1024u, 65536u, 65536u, 131072u, 16u * 1024u * 1024u,
                           128u * 1024u * 1024u, 524288u) &&
        wf_opt_load_bin(buf, len, &mod))
    {
        for (uint32_t f = 0u; f < mod.func_count; f += 1u)
        {
            census_fn(&cs, &mod.funcs[f]);
        }
        printf("section\tkey\tcount\tpercent\n");
        row("total", "functions", cs.fns, 0u);
        row("total", "rows", cs.rows, cs.rows);
        row("total", "blocks", cs.blocks, 0u);
        row("total", "value_rows", cs.value_rows, cs.rows);
        row("total", "edges", cs.edges, cs.rows);
        row("edge_source", "fixed_operands", cs.edges_std, cs.edges);
        row("edge_source", "phi_args", cs.edges_phi, cs.edges);
        row("edge_source", "call_args", cs.edges_call, cs.edges);
        for (uint32_t b = 0u; b < DIST_BUCKETS; b += 1u)
        {
            row("dist_same_bb", dist_names[b], cs.dist_same[b], cs.edges);
        }
        for (uint32_t b = 0u; b < DIST_BUCKETS; b += 1u)
        {
            row("dist_cross_bb", dist_names[b], cs.dist_cross[b], cs.edges);
        }
        row("dist", "use_before_def_row(phi back edge)", cs.dist_backward, cs.edges);
        row("operand_width", "rel_u8", cs.operand_rel8, cs.edges);
        row("operand_width", "rel_u16", cs.operand_rel16, cs.edges);
        row("operand_width", "rel_wider", cs.operand_rel_wide, cs.edges);
        static const char* const use_names[USE_BUCKETS] = {"0", "1", "2", "3", "4", "5+"};
        for (uint32_t b = 0u; b < USE_BUCKETS; b += 1u)
        {
            row("uses_of_computed_value", use_names[b], cs.use_hist[b], cs.value_rows);
        }
        for (uint32_t b = 0u; b < USE_BUCKETS; b += 1u)
        {
            row("uses_of_leaf_value", use_names[b], cs.use_hist_leaf[b], cs.value_rows);
        }
        for (uint32_t c = 0u; c < CLASS_COUNT; c += 1u)
        {
            row("def_class", class_names[c], cs.def_class[c], cs.value_rows);
        }
        for (uint32_t c = 0u; c < CLASS_COUNT; c += 1u)
        {
            row("edge_producer_class", class_names[c], cs.edge_class[c], cs.edges);
        }
        for (uint32_t k = 0u; k < EDGE_KINDS; k += 1u)
        {
            row("edge_kind", edge_kind_names[k], cs.edge_kind[k], cs.edges);
        }
        row("row_width", "fits_rel8_no_aux", cs.rows_fit8, cs.rows);
        row("row_width", "fits_rel16_no_aux", cs.rows_fit16, cs.rows);
        row("row_width", "needs_rel32", cs.rows_need32, cs.rows);
        row("row_width", "needs_wide_payload(list|imm64|alias|backward)", cs.rows_need_aux, cs.rows);
        row("const", "iconst_rows", cs.iconst_rows, cs.rows);
        row("const", "iconst_fit_i16", cs.iconst_fit_i16, cs.iconst_rows);
        row("const", "iconst_fit_i29", cs.iconst_fit_i29, cs.iconst_rows);
        row("total", "max_rows_in_a_function", cs.max_fn_rows, 0u);
        row("total", "rows_in_functions_over_65535_rows", cs.rows_in_fns_over_65535, cs.rows);
        row("match", "mem_ops(LOAD+STORE)", cs.mem_ops, cs.rows);
        row("match", "addr_plain_register", cs.addr_plain, cs.mem_ops);
        row("match", "addr_plain_because_ptradd_shared_or_other_bb", cs.addr_ptradd_shared, cs.mem_ops);
        row("match", "addr_base_disp32", cs.addr_base_disp, cs.mem_ops);
        row("match", "addr_frame", cs.addr_frame, cs.mem_ops);
        row("match", "addr_rip", cs.addr_rip, cs.mem_ops);
        row("match", "addr_indexed", cs.addr_indexed, cs.mem_ops);
        row("match", "store_rows", cs.store_rows, cs.rows);
        row("match", "store_imm32", cs.store_imm, cs.store_rows);
        row("match", "alu_rows", cs.alu_rows, cs.rows);
        row("match", "alu_rhs_imm32", cs.alu_imm, cs.alu_rows);
        row("match", "alu_rhs_load_folded", cs.alu_load_fold, cs.alu_rows);
        row("match", "alu_rhs_load_blocked_multi_use", cs.alu_load_candidate_blocked_uses, cs.alu_rows);
        row("match", "alu_rhs_load_blocked_other_bb", cs.alu_load_candidate_blocked_bb, cs.alu_rows);
        row("match", "alu_rhs_load_blocked_barrier", cs.alu_load_candidate_blocked_bar, cs.alu_rows);
        row("match", "icmp_with_imm32", cs.icmp_imm, cs.op_rows[WF_IR_OP_ICMP]);
        row("match", "cond_br_rows", cs.condbr_rows, cs.rows);
        row("match", "cond_br_icmp_fused", cs.condbr_icmp_fused, cs.condbr_rows);
        row("match", "cond_br_icmp_shared", cs.condbr_icmp_shared, cs.condbr_rows);
        row("match", "cond_br_icmp_other_bb", cs.condbr_icmp_other_bb, cs.condbr_rows);
        row("match", "cond_br_other_producer", cs.condbr_other, cs.condbr_rows);
        row("match", "ext_rows", cs.ext_rows, cs.rows);
        row("match", "ext_load_folded", cs.ext_load_fold, cs.ext_rows);
        row("producer_reads", "current_columns(model)", cs.producer_reads_current, cs.rows);
        row("producer_reads", "fact_byte(model)", cs.producer_reads_fact, cs.rows);
        for (uint32_t k = 0u; k < 16u; k += 1u)
        {
            char name[32];
            snprintf(name, sizeof(name), "bit%u", k);
            row("flags_bit_set", name, cs.flags_bits[k], cs.rows);
        }
        for (uint32_t op = 0u; op < WF_IR_OP_COUNT; op += 1u)
        {
            if (cs.op_rows[op] != 0u)
            {
                char name[64];
                snprintf(name, sizeof(name), "op%u_rows", op);
                row("op", name, cs.op_rows[op], cs.rows);
                snprintf(name, sizeof(name), "op%u_imm_nonzero", op);
                row("op", name, cs.op_imm_nonzero[op], cs.op_rows[op]);
                snprintf(name, sizeof(name), "op%u_alias_nonzero", op);
                row("op", name, cs.op_alias_nonzero[op], cs.op_rows[op]);
                snprintf(name, sizeof(name), "op%u_meta_nonzero", op);
                row("op", name, cs.op_meta_nonzero[op], cs.op_rows[op]);
                snprintf(name, sizeof(name), "op%u_flags_nonzero", op);
                row("op", name, cs.op_flags_nonzero[op], cs.op_rows[op]);
            }
        }
        rc = 0;
    }
    else
    {
        fprintf(stderr, "usage: ir_facts DUMP.wfir\n");
    }
    free(buf);
    return rc;
}
