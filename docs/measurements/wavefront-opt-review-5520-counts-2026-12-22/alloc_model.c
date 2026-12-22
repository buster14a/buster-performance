// One simplified linear scan over B1's rows, with three ways to name what lives across blocks.
//   alloc_model DUMP VARIABLES [FUNCTION]    VARIABLES is WF_VARDUMP's file (ir_census.h)
//
//   SSA values            every value has its own interval, as on main
//   phi webs (ideal)      a phi and its arguments share one interval, even where they interfere
//   one home a variable   each variable with several definitions has one interval; everything else stays a value
//     worst case          a value read in another block other than through its home also gets its own register and a copy
//
// The model: 14 registers, 5 of them saved by the callee. One interval a name, from its first definition to its last use
// in reverse postorder, without holes. An interval that crosses a call needs a callee-saved register. When none is free,
// the lowest weight is spilled whole. Weights are 10^min(depth, 4) with B2's exact depth. Constants, addresses and
// floating values are left out, and so are two-address ties and fixed registers.
//
// A home costs a move for each write whose value is a constant, a phi, a parameter, from another block or already in a
// home, and for each write that would destroy an old value still read later in the block.
#include "census.h"

enum { SSA_VALUES, PHI_WEBS, HOMES, HOMES_WORST, NAMINGS };
enum { REGISTERS = 14, FIRST_CALLEE_SAVED = 9 };

typedef struct Variables // one function's part of the WF_VARDUMP file
{
    uint32_t count, phi_count, write_count, read_count, live_count;
    const uint32_t* definitions; // by variable
    const uint32_t* phis;        // (value, variable)
    const uint32_t* writes;      // (block, variable, value the block leaves in it)
    const uint32_t* reads;       // (block, variable, value from outside the block), by block
    const uint32_t* live;        // (block, variable) live at the block's start
} Variables;

typedef struct Function
{
    const WfOptFunc* fn;
    WfOptB2FuncOut out;
    Variables v;
    uint32_t rows, blocks, names; // names: the rows, then the variables' homes
    uint32_t* block_of;           // by row
    uint32_t* position;           // by row
    uint32_t* start;              // by block
    uint32_t* end;                // by block
    uint32_t* calls;              // positions, ascending
    uint32_t call_count;
    uint32_t* list;    // room for one row's operands
    uint8_t* in_gpr;   // rows whose type a general register holds
    uint8_t* needs;    // rows that need a register
    uint8_t* has_home; // variables
    uint32_t* phi_var; // rows: the variable a phi was placed for
    uint8_t* live_in;  // blocks x variables
    uint8_t* escapes;  // rows read in another block other than through a home
    // Under the naming being tried:
    uint32_t* parent; // names that share an interval
    uint32_t* lo;
    uint32_t* hi;
    uint64_t* weight;
    uint8_t* homed; // rows that live in a home
    uint32_t* via;  // rows: 1 + the variable whose home the current block reads the value from
} Function;

typedef struct Interval
{
    uint32_t lo, hi, name;
    uint64_t weight;
    bool crosses_call;
} Interval;

typedef struct Totals
{
    uint64_t intervals, spilled, spill_refs, moves, live_names;
    uint64_t constant_moves, copy_moves, old_value_moves;
} Totals;

static uint64_t weight_of(const Function* f, uint32_t block)
{
    static const uint64_t power[5] = { 1, 10, 100, 1000, 10000 };
    const uint32_t depth = f->out.loop_depth[block];
    return power[depth < 5u ? depth : 4u];
}

static bool reachable(const Function* f, uint32_t block)
{
    return f->out.rpo_num[block] != UINT32_MAX;
}

static uint32_t find(uint32_t* parent, uint32_t x)
{
    while (parent[x] != x)
    {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

static void join(Function* f, uint32_t a, uint32_t b)
{
    a = find(f->parent, a);
    b = find(f->parent, b);
    f->parent[a] = b;
}

static void cover(Function* f, uint32_t name, uint32_t position)
{
    f->lo[name] = position < f->lo[name] ? position : f->lo[name];
    f->hi[name] = position > f->hi[name] ? position : f->hi[name];
}

// `name` is live at the start of `block`, so also at the end of each predecessor.
static void cover_entry(Function* f, uint32_t name, uint32_t block)
{
    const WfOptBlock* const b = &f->fn->blocks[block];
    cover(f, name, f->start[block]);
    for (uint32_t p = 0; p < b->pred_count; p++)
    {
        const uint32_t pred = f->fn->preds[b->pred_off + p];
        if (reachable(f, pred))
        {
            cover(f, name, f->end[pred]);
        }
    }
}

static bool homed_phi(const Function* f, uint32_t row)
{
    return f->phi_var[row] != UINT32_MAX && f->has_home[f->phi_var[row]] != 0u;
}

// Marks what `block` reads through homes (`on`), or clears it. Reads are sorted by block; *next walks them.
static void mark_reads(Function* f, uint32_t block, uint32_t* next, bool on)
{
    for (; *next < f->v.read_count && f->v.reads[3u * *next] == block; *next += 1u)
    {
        const uint32_t var = f->v.reads[3u * *next + 1u], row = f->v.reads[3u * *next + 2u];
        if (row < f->rows && f->has_home[var] != 0u)
        {
            f->via[row] = on ? var + 1u : 0u;
        }
    }
}

static void place_rows(Function* f)
{
    uint32_t position = 2;
    for (uint32_t r = 0; r < f->out.rpo_count; r++)
    {
        const uint32_t block = f->out.rpo_order[r];
        const WfOptBlock* const b = &f->fn->blocks[block];
        f->start[block] = position;
        position += 2u;
        for (uint32_t i = b->inst_off; i < b->inst_off + b->inst_count; i++)
        {
            f->position[i] = is_phi(f->fn, i) ? f->start[block] : position;
            position += 2u;
            if (is_call(f->fn, i) || f->fn->insts[i].op == WF_IR_OP_INLINE_ASM)
            {
                f->calls[f->call_count++] = f->position[i];
            }
        }
        f->end[block] = position;
        position += 2u;
    }
}

static void classify_rows(Function* f)
{
    const WfOptFunc* const fn = f->fn;
    for (uint32_t block = 0; block < f->blocks; block++)
    {
        for (uint32_t k = 0; k < fn->blocks[block].inst_count; k++)
        {
            f->block_of[fn->blocks[block].inst_off + k] = block;
        }
    }
    for (uint32_t i = 0; i < f->rows; i++)
    {
        const uint8_t type = fn->insts[i].ty, op = fn->insts[i].op;
        const bool free_to_repeat = op == WF_IR_OP_ICONST || op == WF_IR_OP_FCONST || op == WF_IR_OP_SYMADDR ||
                                    op == WF_IR_OP_BLOCKADDR || op == WF_IR_OP_ALLOCA || op == WF_IR_OP_UNDEF;
        f->in_gpr[i] = (type >= WF_IR_TY_I1 && type <= WF_IR_TY_I64) || type == WF_IR_TY_PTR;
        f->needs[i] = f->in_gpr[i] && !free_to_repeat && is_live(&f->out, i) && reachable(f, f->block_of[i]) &&
                      f->out.folded_away[i] == 0u;
        f->phi_var[i] = UINT32_MAX;
    }
    for (uint32_t var = 0; var < f->v.count; var++)
    {
        f->has_home[var] = f->v.definitions[var] > 1u;
    }
    for (uint32_t k = 0; k < f->v.phi_count; k++)
    {
        const uint32_t row = f->v.phis[2u * k], var = f->v.phis[2u * k + 1u];
        if (row < f->rows)
        {
            f->phi_var[row] = var;
            f->has_home[var] = f->has_home[var] && f->in_gpr[row];
        }
    }
    for (uint32_t k = 0; k < f->v.write_count; k++)
    {
        const uint32_t var = f->v.writes[3u * k + 1u], row = f->v.writes[3u * k + 2u];
        if (row < f->rows)
        {
            f->has_home[var] = f->has_home[var] && f->in_gpr[row];
        }
    }
    for (uint32_t k = 0; k < f->v.live_count; k++)
    {
        f->live_in[(size_t)f->v.live[2u * k] * f->v.count + f->v.live[2u * k + 1u]] = 1u;
    }
    uint32_t marked = 0, cleared = 0;
    for (uint32_t block = 0; block < f->blocks; block++)
    {
        const WfOptBlock* const b = &fn->blocks[block];
        mark_reads(f, block, &marked, true);
        for (uint32_t i = b->inst_off; i < b->inst_off + b->inst_count && reachable(f, block); i++)
        {
            const uint32_t n = is_phi(fn, i) || !is_live(&f->out, i) ? 0u : operands(fn, i, f->list);
            for (uint32_t k = 0; k < n; k++)
            {
                const uint32_t x = f->list[k];
                if (x < f->rows && f->needs[x] != 0u && f->block_of[x] != block && f->via[x] == 0u)
                {
                    f->escapes[x] = 1u;
                }
            }
        }
        mark_reads(f, block, &cleared, false);
    }
}

// The value `block` gets for `var` from outside, or UINT32_MAX when it reads none.
static uint32_t old_value(const Function* f, uint32_t block, uint32_t var)
{
    uint32_t value = UINT32_MAX;
    for (uint32_t r = 0; r < f->v.read_count && value == UINT32_MAX; r++)
    {
        value = f->v.reads[3u * r] == block && f->v.reads[3u * r + 1u] == var ? f->v.reads[3u * r + 2u] : value;
    }
    return value;
}

static bool read_after(Function* f, uint32_t value, uint32_t row)
{
    const WfOptBlock* const b = &f->fn->blocks[f->block_of[row]];
    bool found = false;
    for (uint32_t i = b->inst_off; i < b->inst_off + b->inst_count && !found; i++)
    {
        const bool later = f->position[i] > f->position[row] && is_live(&f->out, i);
        const uint32_t n = later ? operands(f->fn, i, f->list) : 0u;
        for (uint32_t k = 0; k < n; k++)
        {
            found = found || f->list[k] == value;
        }
    }
    return found;
}

static void name_homes(Function* f, bool worst, Totals* t)
{
    for (uint32_t k = 0; k < f->v.write_count; k++)
    {
        const uint32_t block = f->v.writes[3u * k], var = f->v.writes[3u * k + 1u], row = f->v.writes[3u * k + 2u];
        const WfOptBlock* const b = &f->fn->blocks[block];
        bool leaves = false;
        for (uint32_t s = 0; s < b->succ_count; s++)
        {
            leaves = leaves || f->live_in[(size_t)f->fn->succs[b->succ_off + s] * f->v.count + var] != 0u;
        }
        if (f->has_home[var] == 0u || !reachable(f, block) || row >= f->rows || !leaves)
        {
            continue;
        }
        cover(f, f->rows + var, f->end[block]);
        if (f->fn->insts[row].op == WF_IR_OP_UNDEF)
        {
            continue;
        }
        const uint64_t w = weight_of(f, block);
        if (f->needs[row] == 0u)
        {
            t->moves += w;
            t->constant_moves += w;
            continue;
        }
        bool in_place = f->block_of[row] == block && !is_phi(f->fn, row) && f->fn->insts[row].op != WF_IR_OP_PARAM &&
                        f->homed[row] == 0u && !(worst && f->escapes[row] != 0u);
        if (in_place)
        {
            const uint32_t old = old_value(f, block, var);
            if (old < f->rows && read_after(f, old, row))
            {
                in_place = false;
                t->old_value_moves += w;
            }
        }
        if (in_place)
        {
            f->homed[row] = 1u;
            join(f, row, f->rows + var);
        }
        else
        {
            t->moves += w;
            t->copy_moves += w;
        }
    }
    for (uint32_t i = 0; i < f->rows; i++)
    {
        if (f->needs[i] != 0u && homed_phi(f, i))
        {
            if (worst && f->escapes[i] != 0u)
            {
                t->moves += weight_of(f, f->block_of[i]);
            }
            else
            {
                f->homed[i] = 1u;
                join(f, i, f->rows + f->phi_var[i]);
            }
        }
    }
    for (uint32_t k = 0; k < f->v.live_count; k++)
    {
        const uint32_t block = f->v.live[2u * k], var = f->v.live[2u * k + 1u];
        if (f->has_home[var] != 0u && reachable(f, block))
        {
            cover_entry(f, f->rows + var, block);
        }
    }
}

// Extends every name over its definitions and uses, and adds up what spilling it would cost.
static void cover_uses(Function* f, int naming)
{
    const WfOptFunc* const fn = f->fn;
    const bool homes = naming >= HOMES;
    uint32_t marked = 0, cleared = 0;
    for (uint32_t i = 0; i < f->rows; i++)
    {
        if (f->needs[i] != 0u)
        {
            cover(f, i, f->position[i]);
            f->weight[i] += is_phi(fn, i) ? 0u : weight_of(f, f->block_of[i]);
        }
    }
    for (uint32_t block = 0; block < f->blocks; block++)
    {
        const WfOptBlock* const b = &fn->blocks[block];
        if (homes)
        {
            mark_reads(f, block, &marked, true);
        }
        for (uint32_t i = b->inst_off; i < b->inst_off + b->inst_count && reachable(f, block); i++)
        {
            const uint32_t n = is_phi(fn, i) || !is_live(&f->out, i) ? 0u : operands(fn, i, f->list);
            for (uint32_t k = 0; k < n; k++)
            {
                const uint32_t x = f->list[k];
                const bool from_home = x < f->rows && f->via[x] != 0u && fn->insts[x].op != WF_IR_OP_UNDEF;
                if (from_home || (x < f->rows && f->needs[x] != 0u))
                {
                    const uint32_t name = from_home ? f->rows + f->via[x] - 1u : x;
                    cover(f, name, f->position[i]);
                    f->weight[name] += weight_of(f, block);
                }
            }
        }
        if (homes)
        {
            mark_reads(f, block, &cleared, false);
        }
    }
    for (uint32_t i = 0; i < f->rows; i++)
    {
        const uint32_t block = f->block_of[i];
        const uint32_t args = is_phi(fn, i) && is_live(&f->out, i) && reachable(f, block) ? phi_arg_count(fn, i) : 0u;
        for (uint32_t k = 0; k < args; k++)
        {
            const uint32_t arg = phi_arg(fn, i, k), pred = fn->preds[fn->blocks[block].pred_off + k];
            if (arg < f->rows && f->needs[arg] != 0u)
            {
                if (reachable(f, pred) && !(homes && homed_phi(f, i)))
                {
                    cover(f, arg, f->end[pred]);
                }
                if (naming == PHI_WEBS && f->needs[i] != 0u)
                {
                    join(f, i, arg);
                }
            }
        }
    }
    const uint32_t stride = f->out.live_in_bits != NULL ? f->out.live_in_stride_u64 : 0u;
    for (uint32_t block = 0; block < f->blocks && stride != 0u; block++)
    {
        for (uint32_t x = 0; x < f->out.live_in_xbb_count && reachable(f, block); x++)
        {
            const uint32_t row = f->out.live_in_xbb_val[x];
            const uint64_t word = f->out.live_in_bits[(size_t)block * stride + x / 64u];
            if (((word >> (x & 63u)) & 1u) != 0u && f->needs[row] != 0u && !(homes && f->homed[row] != 0u))
            {
                cover_entry(f, row, block);
            }
        }
    }
}

static uint64_t live_names(const Function* f, int naming)
{
    uint8_t* const seen = calloc(f->names, 1);
    uint64_t count = 0;
    for (uint32_t x = 0; f->out.live_in_bits != NULL && f->out.live_in_stride_u64 != 0u && x < f->out.live_in_xbb_count; x++)
    {
        const uint32_t row = f->out.live_in_xbb_val[x];
        seen[row] = !(naming >= HOMES && f->homed[row] != 0u);
    }
    for (uint32_t k = 0; naming >= HOMES && k < f->v.live_count; k++)
    {
        const uint32_t var = f->v.live[2u * k + 1u];
        seen[f->rows + var] = f->has_home[var];
    }
    for (uint32_t i = 0; i < f->names; i++)
    {
        count += seen[i];
    }
    free(seen);
    return count;
}

static int by_start(const void* a, const void* b)
{
    const Interval* const x = a;
    const Interval* const y = b;
    return x->lo != y->lo ? (x->lo < y->lo ? -1 : 1) : (x->name > y->name) - (x->name < y->name);
}

static bool crosses_call(const Function* f, const Interval* iv)
{
    uint32_t lo = 0, hi = f->call_count;
    while (lo < hi)
    {
        const uint32_t mid = (lo + hi) / 2u;
        if (f->calls[mid] > iv->lo)
        {
            hi = mid;
        }
        else
        {
            lo = mid + 1u;
        }
    }
    return lo < f->call_count && f->calls[lo] < iv->hi;
}

enum { NO_PLACE = 0xFF, SPILLED = 0xFE };

static void scan(Function* f, uint8_t* place, Totals* t)
{
    Interval* const iv = calloc(f->names, sizeof(*iv));
    uint32_t* const index = malloc((size_t)f->names * 4u);
    uint32_t count = 0;
    memset(index, 0xFF, (size_t)f->names * 4u);
    memset(place, NO_PLACE, f->names);
    for (uint32_t i = 0; i < f->names; i++)
    {
        if (f->lo[i] != UINT32_MAX)
        {
            const uint32_t name = find(f->parent, i);
            if (index[name] == UINT32_MAX)
            {
                index[name] = count;
                iv[count++] = (Interval){ .lo = f->lo[i], .hi = f->hi[i], .name = name };
            }
            Interval* const x = &iv[index[name]];
            x->lo = f->lo[i] < x->lo ? f->lo[i] : x->lo;
            x->hi = f->hi[i] > x->hi ? f->hi[i] : x->hi;
            x->weight += f->weight[i];
        }
    }
    for (uint32_t k = 0; k < count; k++)
    {
        iv[k].crosses_call = crosses_call(f, &iv[k]);
    }
    qsort(iv, count, sizeof(*iv), by_start);
    const Interval* holder[REGISTERS] = { NULL };
    for (uint32_t k = 0; k < count; k++)
    {
        const int first = iv[k].crosses_call ? FIRST_CALLEE_SAVED : 0;
        int reg = -1, cheapest = first;
        for (int r = 0; r < REGISTERS; r++)
        {
            holder[r] = holder[r] != NULL && holder[r]->hi <= iv[k].lo ? NULL : holder[r];
        }
        for (int r = first; r < REGISTERS && reg < 0; r++)
        {
            reg = holder[r] == NULL ? r : -1;
        }
        if (reg < 0)
        {
            for (int r = first; r < REGISTERS; r++)
            {
                cheapest = holder[r]->weight < holder[cheapest]->weight ? r : cheapest;
            }
            const bool evict = holder[cheapest]->weight < iv[k].weight;
            const Interval* const spilled = evict ? holder[cheapest] : &iv[k];
            t->spilled += 1u;
            t->spill_refs += spilled->weight;
            place[spilled->name] = SPILLED;
            reg = evict ? cheapest : -1;
        }
        if (reg >= 0)
        {
            holder[reg] = &iv[k];
            place[iv[k].name] = (uint8_t)reg;
        }
    }
    t->intervals += count;
    free(iv);
    free(index);
}

// A move for each phi argument that is a constant or that sits somewhere else than its phi.
static void edge_moves(Function* f, int naming, const uint8_t* place, Totals* t)
{
    const WfOptFunc* const fn = f->fn;
    for (uint32_t i = 0; i < f->rows; i++)
    {
        const uint32_t block = f->block_of[i];
        const bool counts = is_phi(fn, i) && f->needs[i] != 0u && !(naming >= HOMES && homed_phi(f, i));
        const uint32_t args = counts ? phi_arg_count(fn, i) : 0u;
        for (uint32_t k = 0; k < args; k++)
        {
            const uint32_t arg = phi_arg(fn, i, k), pred = fn->preds[fn->blocks[block].pred_off + k];
            if (arg < f->rows && reachable(f, pred) && fn->insts[arg].op != WF_IR_OP_UNDEF)
            {
                const uint32_t from = find(f->parent, arg), to = find(f->parent, i);
                const bool apart = from != to && (place[from] != place[to] || place[from] == SPILLED);
                const uint64_t a = weight_of(f, pred), b = weight_of(f, block);
                t->moves += f->needs[arg] == 0u || apart ? (a < b ? a : b) : 0u;
            }
        }
    }
}

static void try_naming(Function* f, int naming, Totals* t)
{
    uint8_t* const place = malloc(f->names);
    for (uint32_t i = 0; i < f->names; i++)
    {
        f->parent[i] = i;
        f->lo[i] = UINT32_MAX;
        f->hi[i] = 0u;
        f->weight[i] = 0u;
    }
    memset(f->homed, 0, f->rows);
    if (naming >= HOMES)
    {
        name_homes(f, naming == HOMES_WORST, t);
    }
    cover_uses(f, naming);
    t->live_names += live_names(f, naming);
    scan(f, place, t);
    edge_moves(f, naming, place, t);
    free(place);
}

int main(int argc, char** argv)
{
    if (argc != 3 && argc != 4)
    {
        die("usage", "alloc_model DUMP VARIABLES [FUNCTION]");
    }
    load_dump(argv[1]);
    size_t size = 0;
    const uint32_t* const words = read_file(argv[2], &size);
    const uint32_t** const at = calloc(mod.func_count, sizeof(*at));
    for (const uint32_t* p = words; p < words + size / 4u;)
    {
        at[p[0]] = p;
        p += 6u + (size_t)p[1] + 2u * (size_t)p[2] + 3u * ((size_t)p[3] + p[4]) + 2u * (size_t)p[5];
    }
    Totals totals[NAMINGS] = { 0 };
    uint64_t homes = 0;
    for (uint32_t fi = 0; fi < mod.func_count; fi++)
    {
        if (argc == 4 && strcmp(argv[3], fn_name(fi)) != 0)
        {
            continue;
        }
        Function f = { .fn = &mod.funcs[fi], .out = run_b2(fi, WF_B2_K_LIVE | WF_B2_K_MATCH) };
        const uint32_t* const h = at[fi];
        if (h != NULL)
        {
            f.v = (Variables){ .count = h[1], .phi_count = h[2], .write_count = h[3], .read_count = h[4], .live_count = h[5] };
            f.v.definitions = h + 6;
            f.v.phis = f.v.definitions + f.v.count;
            f.v.writes = f.v.phis + 2u * (size_t)f.v.phi_count;
            f.v.reads = f.v.writes + 3u * (size_t)f.v.write_count;
            f.v.live = f.v.reads + 3u * (size_t)f.v.read_count;
        }
        f.rows = f.fn->inst_count;
        f.blocks = f.fn->block_count;
        f.names = f.rows + f.v.count + 1u;
        const size_t rows = (size_t)f.rows + 1u, blocks = (size_t)f.blocks + 1u, vars = (size_t)f.v.count + 1u;
        f.block_of = calloc(rows, 4);
        f.position = calloc(rows, 4);
        f.start = calloc(blocks, 4);
        f.end = calloc(blocks, 4);
        f.calls = calloc(rows, 4);
        f.list = calloc((size_t)f.fn->call_arg_count + 3u, 4);
        f.in_gpr = calloc(rows, 1);
        f.needs = calloc(rows, 1);
        f.has_home = calloc(vars, 1);
        f.phi_var = calloc(rows, 4);
        f.live_in = calloc(blocks * vars, 1);
        f.escapes = calloc(rows, 1);
        f.parent = calloc(f.names, 4);
        f.lo = calloc(f.names, 4);
        f.hi = calloc(f.names, 4);
        f.weight = calloc(f.names, 8);
        f.homed = calloc(rows, 1);
        f.via = calloc(rows, 4);
        place_rows(&f);
        classify_rows(&f);
        for (int naming = 0; naming < NAMINGS; naming++)
        {
            try_naming(&f, naming, &totals[naming]);
        }
        for (uint32_t var = 0; var < f.v.count; var++)
        {
            homes += f.has_home[var];
        }
        void* const owned[] = { f.block_of, f.position, f.start,  f.end, f.calls, f.list,   f.in_gpr, f.needs, f.has_home,
                                f.phi_var,  f.live_in,  f.escapes, f.parent, f.lo, f.hi, f.weight, f.homed, f.via };
        for (size_t i = 0; i < sizeof(owned) / sizeof(owned[0]); i++)
        {
            free(owned[i]);
        }
    }
    static const char* const label[NAMINGS] = { "SSA values", "phi webs (ideal)", "one home a variable", "  worst case" };
    const double base = (double)(totals[0].spill_refs + totals[0].moves);
    printf("%-20s %9s %8s %11s %9s %10s %6s %12s\n", "", "intervals", "spilled", "spill refs", "moves", "refs+moves", "ratio",
           "across blocks");
    for (int n = 0; n < NAMINGS; n++)
    {
        const Totals* const t = &totals[n];
        printf("%-20s %9lu %8lu %11lu %9lu %10lu %5.2fx %12lu\n", label[n], t->intervals, t->spilled, t->spill_refs, t->moves,
               t->spill_refs + t->moves, (double)(t->spill_refs + t->moves) / base, t->live_names);
    }
    printf("homes %lu; their moves: constants %lu, copies %lu, of those to save an old value %lu\n", homes,
           totals[HOMES].constant_moves, totals[HOMES].copy_moves, totals[HOMES].old_value_moves);
    return 0;
}
