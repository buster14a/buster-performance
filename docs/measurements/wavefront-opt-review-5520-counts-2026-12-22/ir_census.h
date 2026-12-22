// Measurement only, called from the hooks in ir_census.patch: what B1 hands its SSA builder, before Cytron construction.
//
//   WF_VARDUMP=FILE   wf_opt_b1_test writes each function's variables, for alloc_model
//   WF_LEXDUMP=FILE   wf_opt_b1_test writes the parser's loop nesting at every block
//   WF_LEXIN=FILE     wf_opt_b2_test weighs blocks by that nesting instead of the exact loop depth, in functions without labels
//   WF_LEXALL=1       ... and in functions with labels
//
// A run of wf_opt_b1_test also prints its variables, and the phis a demand-driven SSA builder would place, to stderr.
#include <stdio.h>
#include <stdlib.h>

#define CENSUS_BLOCKS (1u << 20)

static uint32_t census_depth;     // loops open where the parser is
static uint32_t census_has_label; // the function has a label or a goto
static uint32_t census_block_depth[CENSUS_BLOCKS];
static uint32_t census_fn; // the function B2 is working on

static struct
{
    unsigned long functions, cross, single_entry, single_later, several;
    unsigned long demand_phis, demand_args, cytron_phis, cytron_args;
} census;

static void census_begin_function(void)
{
    census_depth = 0u;
    census_has_label = 0u;
    census_block_depth[0] = 0u;
}

static void census_place_block(uint32_t bb)
{
    if (bb < CENSUS_BLOCKS)
    {
        census_block_depth[bb] = census_depth;
    }
}

static FILE* census_file(const char* variable, const char* mode)
{
    const char* const path = getenv(variable);
    FILE* const f = path != NULL ? fopen(path, mode) : NULL;
    if (path != NULL && f == NULL)
    {
        fprintf(stderr, "census: cannot open %s\n", path);
        exit(1);
    }
    return f;
}

static void census_dump_depth(uint32_t fn_idx, uint32_t blocks)
{
    static FILE* f;
    static bool opened;
    if (!opened)
    {
        opened = true;
        f = census_file("WF_LEXDUMP", "wb");
    }
    if (f != NULL)
    {
        const uint32_t head[3] = { fn_idx, blocks, census_has_label };
        fwrite(head, 4u, 3u, f);
        fwrite(census_block_depth, 4u, blocks, f);
        fflush(f);
    }
}

static void census_use_parser_depth(uint32_t* depth, uint32_t blocks)
{
    static uint32_t* at[1u << 16]; // by function: its index, blocks, has_label and depths
    static bool loaded, everywhere;
    if (!loaded)
    {
        loaded = true;
        everywhere = getenv("WF_LEXALL") != NULL;
        FILE* const f = census_file("WF_LEXIN", "rb");
        if (f != NULL)
        {
            fseek(f, 0, SEEK_END);
            const size_t words = (size_t)ftell(f) / 4u;
            rewind(f);
            uint32_t* const all = (uint32_t*)malloc(words * 4u);
            if (all == NULL || fread(all, 4u, words, f) != words)
            {
                fprintf(stderr, "census: cannot read WF_LEXIN\n");
                exit(1);
            }
            for (size_t i = 0u; i < words; i += 3u + all[i + 1u])
            {
                at[all[i]] = all + i;
            }
            fclose(f);
        }
    }
    const uint32_t* const mine = at[census_fn];
    if (mine != NULL && mine[1] == blocks && (everywhere || mine[2] == 0u))
    {
        memcpy(depth, mine + 3, (size_t)blocks * 4u);
    }
}

// (block, variable) pairs live at a block's start, by a backward worklist from the reads. Bit 0 of `state` is a write in
// the block, bit 1 is live at its start.
static uint32_t census_live_in(const WfOptSsaBuilder* b, const WfOptFunc* fn, uint8_t* state, uint32_t* pairs)
{
    const size_t vars = b->var_count;
    uint32_t count = 0u;
    for (uint32_t bb = 0u; bb < b->block_count; bb += 1u)
    {
        for (uint32_t w = b->bb_write_head[bb]; w != UINT32_MAX; w = b->writes[w].next_in_bb)
        {
            state[bb * vars + b->writes[w].var_id] |= 1u;
        }
    }
    for (uint32_t bb = 0u; bb < b->block_count; bb += 1u)
    {
        for (uint32_t r = b->bb_read_head[bb]; r != UINT32_MAX; r = b->ssa_read_next[r])
        {
            uint8_t* const s = &state[bb * vars + b->ssa_read_var[r]];
            if ((*s & 2u) == 0u)
            {
                *s |= 2u;
                pairs[2u * count] = bb;
                pairs[2u * count + 1u] = b->ssa_read_var[r];
                count += 1u;
            }
        }
    }
    for (uint32_t head = 0u; head < count; head += 1u)
    {
        const WfOptBlock* const block = &fn->blocks[pairs[2u * head]];
        const uint32_t var = pairs[2u * head + 1u];
        for (uint32_t p = 0u; p < block->pred_count; p += 1u)
        {
            const uint32_t pred = fn->preds[block->pred_off + p];
            uint8_t* const s = &state[pred * vars + var];
            if (*s == 0u)
            {
                *s = 2u;
                pairs[2u * count] = pred;
                pairs[2u * count + 1u] = var;
                count += 1u;
            }
        }
    }
    return count;
}

static uint32_t census_find(uint32_t* parent, uint32_t x)
{
    while (parent[x] != x)
    {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

// The phis a builder driven by reads would keep: one at each join a variable is live into, less those whose arguments
// all name one value. A value is 2k for "live at the start of pair k" and 2k + 1 for "written in pair k".
static void census_demand_ssa(const WfOptSsaBuilder* b, const WfOptFunc* fn)
{
    census.functions += 1u;
    for (uint32_t v = 0u; v < b->var_count; v += 1u)
    {
        const WfOptSsaVar* const s = &b->vars[v];
        if (s->is_stack_homed == 0u && s->has_cross_bb_read != 0u)
        {
            census.cross += 1u;
            census.single_entry += s->def_count == 1u && s->last_def_bb == 0u;
            census.single_later += s->def_count == 1u && s->last_def_bb != 0u;
            census.several += s->def_count > 1u;
        }
    }
    const size_t vars = b->var_count, pairs_cap = (size_t)b->block_count * vars;
    if (pairs_cap == 0u || b->ssa_read_count == 0u)
    {
        return;
    }
    uint8_t* const state = (uint8_t*)calloc(pairs_cap, 1u);
    uint32_t* const pairs = (uint32_t*)malloc(pairs_cap * 8u);
    uint32_t* const parent = (uint32_t*)malloc(pairs_cap * 8u);
    const uint32_t count = census_live_in(b, fn, state, pairs);
    for (size_t i = 0u; i < pairs_cap * 2u; i += 1u)
    {
        parent[i] = (uint32_t)i;
    }
    bool changed = true;
    while (changed)
    {
        changed = false;
        for (uint32_t i = 0u; i < count; i += 1u)
        {
            const uint32_t var = pairs[2u * i + 1u], self = (uint32_t)(pairs[2u * i] * vars + var) * 2u;
            const WfOptBlock* const block = &fn->blocks[pairs[2u * i]];
            uint32_t only = UINT32_MAX;
            bool one = census_find(parent, self) == self;
            for (uint32_t p = 0u; p < block->pred_count && one; p += 1u)
            {
                const uint32_t pair = (uint32_t)(fn->preds[block->pred_off + p] * vars + var);
                const uint32_t value = (state[pair] & 1u) != 0u ? pair * 2u + 1u : census_find(parent, pair * 2u);
                one = value == self || only == UINT32_MAX || value == only;
                only = value == self ? only : value;
            }
            if (one && only != UINT32_MAX)
            {
                parent[self] = only;
                changed = true;
            }
        }
    }
    for (uint32_t i = 0u; i < count; i += 1u)
    {
        const uint32_t self = (uint32_t)(pairs[2u * i] * vars + pairs[2u * i + 1u]) * 2u;
        const uint32_t preds = fn->blocks[pairs[2u * i]].pred_count;
        if (parent[self] == self && preds >= 2u)
        {
            census.demand_phis += 1u;
            census.demand_args += preds;
        }
    }
    free(state);
    free(pairs);
    free(parent);
}

static uint32_t* census_phis; // (value, variable) of the function's variable phis
static uint32_t census_phi_cap;

static void census_phi(uint32_t index, uint32_t value, uint32_t var, uint32_t preds)
{
    if (index >= census_phi_cap)
    {
        census_phi_cap = index * 2u + 64u;
        census_phis = (uint32_t*)realloc(census_phis, (size_t)census_phi_cap * 8u);
    }
    census_phis[2u * index] = value;
    census_phis[2u * index + 1u] = var;
    census.cytron_phis += 1u;
    census.cytron_args += preds;
}

// One function's variables: definitions, phis, the last write of each block, the reads of values from outside each block
// and the (block, variable) pairs live at a block's start. Values are final row ids; `drafts` is NULL when draft ids are.
static void census_dump_variables(const WfOptSsaBuilder* b, const WfOptFunc* fn, uint32_t fn_idx, uint32_t phi_count,
                                  const uint32_t* reads, const uint32_t* drafts)
{
    static FILE* f;
    static bool opened;
    if (!opened)
    {
        opened = true;
        f = census_file("WF_VARDUMP", "wb");
    }
    if (f == NULL)
    {
        return;
    }
    const size_t pairs_cap = (size_t)b->block_count * b->var_count;
    uint8_t* const state = (uint8_t*)calloc(pairs_cap + 1u, 1u);
    uint32_t* const pairs = (uint32_t*)malloc((pairs_cap + 1u) * 8u);
    const uint32_t live = census_live_in(b, fn, state, pairs);
    const uint32_t head[6] = { fn_idx, b->var_count, phi_count, b->write_count, b->ssa_read_count, live };
    fwrite(head, 4u, 6u, f);
    for (uint32_t v = 0u; v < b->var_count; v += 1u)
    {
        fwrite(&b->vars[v].def_count, 4u, 1u, f);
    }
    fwrite(census_phis, 8u, phi_count, f);
    for (uint32_t w = 0u; w < b->write_count; w += 1u)
    {
        const uint32_t value = b->writes[w].val_inst;
        const uint32_t row = (value & BUSTER_WF_IR_SSA_READ_TAG) != 0u ? reads[value & ~BUSTER_WF_IR_SSA_READ_TAG]
                             : drafts != NULL                         ? drafts[value]
                                                                      : value;
        const uint32_t rec[3] = { b->writes[w].bb, b->writes[w].var_id, row };
        fwrite(rec, 4u, 3u, f);
    }
    for (uint32_t bb = 0u; bb < b->block_count; bb += 1u)
    {
        for (uint32_t r = b->bb_read_head[bb]; r != UINT32_MAX; r = b->ssa_read_next[r])
        {
            const uint32_t rec[3] = { bb, b->ssa_read_var[r], reads[r] };
            fwrite(rec, 4u, 3u, f);
        }
    }
    fwrite(pairs, 8u, live, f);
    fflush(f);
    free(state);
    free(pairs);
}

__attribute__((destructor)) static void census_report(void)
{
    if (census.functions != 0u)
    {
        fprintf(stderr, "variables read in another block: %lu; one definition in the entry block %lu, one elsewhere %lu, several %lu\n",
                census.cross, census.single_entry, census.single_later, census.several);
        fprintf(stderr, "variable phis: Cytron %lu with %lu arguments; demand-driven %lu with %lu\n", census.cytron_phis,
                census.cytron_args, census.demand_phis, census.demand_args);
    }
}
