// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Join a baseline trace to two real objects. Demand the same instructions,
// tables and resolved targets modulo only the predicted displacement changes.
#define BUSTER_EXAMINE
#include "../kit/plans.c"

typedef struct Check Check;
struct Check
{
    Image a;
    Image b;
    uint32_t minimum;
    Plan plan;
    uint64_t fns;
    uint64_t moved;
    uint64_t code;
    uint64_t refs;
    uint64_t changed;
    uint64_t shorter;
    uint64_t longer;
    int64_t branches;
    uint64_t a_long;
    uint64_t b_long;
    uint64_t shorter_ir;
    uint64_t longer_ir;
    uint64_t diff_ir;
    uint64_t diff_ins;
};

static const char* next_line(const char* line)
{
    const char* const nl = strchr(line, '\n');
    require(nl != NULL, "missing normalized line", 0);
    return nl + 1;
}

// A changed line can differ only at the one printed RBP displacement.
// Include all following jump table entries in their jump's comparison.
static void same_line(const char** ap, const char** bp, int32_t x, int32_t y, uint64_t addr)
{
    const char* a = *ap;
    const char* b = *bp;
    const char* const an = next_line(a);
    const char* const bn = next_line(b);
    if (x != y)
    {
        char before[32];
        char after[32];
        require(x < 0 && y < 0 && x > INT32_MIN && y > INT32_MIN, "invalid signed offset", addr);
        const int ax = snprintf(before, sizeof(before), "-0x%x(%%rbp", (uint32_t)-x);
        const int by = snprintf(after, sizeof(after), "-0x%x(%%rbp", (uint32_t)-y);
        require(ax > 0 && by > 0 && ax < (int)sizeof(before) && by < (int)sizeof(after), "offset length", addr);
        const char* const s = memmem(a, an - a, before, ax);
        const char* const t = memmem(b, bn - b, after, by);
        require(s != NULL && t != NULL && s - a == t - b && memcmp(a, b, s - a) == 0, "offset position", addr);
        a = s + ax;
        b = t + by;
    }
    require(an - a == bn - b && memcmp(a, b, an - a) == 0, "normalized instruction changed", addr);
    *ap = an;
    *bp = bn;
    while (**ap == ' ' || **bp == ' ')
    {
        const char* const at = next_line(*ap);
        const char* const bt = next_line(*bp);
        require(at - *ap == bt - *bp && memcmp(*ap, *bp, at - *ap) == 0, "table target changed", addr);
        *ap = at;
        *bp = bt;
    }
}

static int32_t predict(const Frame* f, const Replay* p, Reference a, bool changed)
{
    int32_t result = a.disp;
    const int64_t d = -(int64_t)a.disp - f->bias;
    if (changed && a.base_bp && d > 0 && d <= f->items[f->local_count - 1].depth)
    {
        const uint32_t k = containing(f, (uint32_t)d);
        require(k < f->local_count, "not a local", d);
        const Item* const it = &f->items[k];
        const uint32_t into = it->depth - (uint32_t)d;
        require(into + (a.lea ? 1 : a.width) <= align_up(it->size, 8) && !a.indexed && !a.evex,
                "reference outside modeled domain", d);
        result = -(int32_t)(f->bias + p->depth[k] - into);
    }
    return result;
}

static void compare(const Frame* f, void* context)
{
    Check* const c = context;
    const WfObjFunc* const funcs = c->a.obj.funcs.data;
    const WfObjFunc* const fa = bsearch(f->name, funcs, c->a.obj.funcs.count, sizeof(*funcs), function_name);
    require(fa != NULL, "missing function", 0);
    const uint32_t k = (uint32_t)(fa - funcs);
    const WfObjFunc* const fb = &((const WfObjFunc*)c->b.obj.funcs.data)[k];
    const WfObjInsn* const ia = c->a.obj.insns.data;
    const WfObjInsn* const ib = c->b.obj.insns.data;
    require(strcmp(fa->name, fb->name) == 0 && fa->insn_count == fb->insn_count && c->a.saves[k] == c->b.saves[k],
            "function, instruction count or pushes changed", k);
    Replay p = { 0 };
    Delta d = { 0 };
    if (c->minimum != 0 && eligible(f) && f->local_count >= c->minimum && f->items[f->local_count - 1].depth > 80)
    {
        p.order = allocate(f->n, sizeof(Rank));
        p.depth = allocate(f->n, sizeof(uint32_t));
        p.size = allocate(f->n, sizeof(uint32_t));
        p.seen = allocate(f->n, sizeof(bool));
        d = propose(f, &p, c->plan);
        c->moved += d.moved;
        c->fns += d.moved > 0;
    }
    const char* ta = (const char*)c->a.obj.text.data + fa->text_at;
    const char* tb = (const char*)c->b.obj.text.data + fb->text_at;
    uint32_t j = fb->insn_first;
    Pair shorter = { 0 };
    Pair longer = { 0 };
    for (uint32_t i = fa->insn_first; i < fa->insn_end; i += 1)
    {
        if (!ia[i].padding)
        {
            while (j < fb->insn_end && ib[j].padding)
            {
                j += 1;
            }
            require(j < fb->insn_end && ib[j].ordinal == ia[i].ordinal, "misaligned instructions", ia[i].addr);
            const Reference a = c->a.refs[i];
            const Reference b = c->b.refs[j];
            const int32_t want = predict(f, &p, a, d.moved != 0);
            if (want != b.disp)
            {
                fprintf(stderr, "%s #%u before=%d predicted=%d actual=%d\n", f->name, ia[i].ordinal, a.disp, want, b.disp);
            }
            require(want == b.disp && a.width == b.width && a.base_bp == b.base_bp && a.indexed == b.indexed &&
                    a.evex == b.evex && a.lea == b.lea && a.write == b.write && a.read == b.read,
                    "unexpected stack operand", ia[i].addr);
            same_line(&ta, &tb, a.disp, b.disp, ia[i].addr);
            const int32_t delta = (int32_t)ia[i].size - (int32_t)ib[j].size;
            const uint64_t ha = c->a.hits == NULL ? 0 : c->a.hits[i];
            const uint64_t hb = c->b.hits == NULL ? 0 : c->b.hits[j];
            c->diff_ir += ha < hb ? hb - ha : ha - hb;
            c->diff_ins += ha != hb;
            c->code += 1;
            if (a.base_bp && a.disp < 0)
            {
                c->refs += 1;
                c->changed += a.disp != b.disp;
                require(delta == a.bytes - b.bytes && (a.evex || (a.bytes == (a.disp < -128 ? 4 : 1) &&
                        b.bytes == (b.disp < -128 ? 4 : 1))), "unexpected displacement size", ia[i].addr);
                c->a_long += a.bytes == 4 ? ha : 0;
                c->b_long += b.bytes == 4 ? hb : 0;
                if (delta == 3)
                {
                    shorter = plus(shorter, (Pair){ 1, ha });
                }
                else if (delta == -3)
                {
                    longer = plus(longer, (Pair){ 1, ha });
                }
            }
            else if (delta != 0)
            {
                require(ia[i].mnemonic[0] == 'j' && ib[j].mnemonic[0] == 'j', "unexpected length change", ia[i].addr);
                c->branches += delta;
            }
            j += 1;
        }
    }
    require(*ta == '\0' && *tb == '\0', "extra instruction", k);
    require(shorter.sites == d.shorter.sites && shorter.hits == d.shorter.hits &&
            longer.sites == d.longer.sites && longer.hits == d.longer.hits, "projection differed", k);
    c->shorter += shorter.sites;
    c->longer += longer.sites;
    c->shorter_ir += shorter.hits;
    c->longer_ir += longer.hits;
    free(p.seen);
    free(p.size);
    free(p.depth);
    free(p.order);
}

int main(int argc, char** argv)
{
    require(argc == 5 || argc == 9, "usage: compare MODE BASE.o BASE.frames HEAD.o [BASE BASE.cg HEAD HEAD.cg]", argc);
    const bool plain = strcmp(argv[1], "identity") == 0;
    const bool guarded = strcmp(argv[1], "guard") == 0;
    require(plain || guarded || strcmp(argv[1], "six") == 0, "unknown mode", 0);
    Check c = {
        .minimum = plain ? 0 : 6,
        .plan = guarded ? GUARDED : WINDOW256,
    };
    decode(&c.a, argv[2]);
    decode(&c.b, argv[4]);
    const WfObj* const a = &c.a.obj;
    const WfObj* const b = &c.b.obj;
    char why[1024] = "function count";
    require(a->funcs.count == b->funcs.count && wf_obj_same_text("data and symbols", (const char*)a->text.data + a->data_text_at,
            (const char*)b->text.data + b->data_text_at, why, sizeof(why)), why, 0);
    if (argc == 9)
    {
        count_executed(&c.a, argv[5], argv[6]);
        count_executed(&c.b, argv[7], argv[8]);
    }
    frames(&c.a, argv[3], compare, &c);
    const int64_t text = (int64_t)a->sections[a->text_section].sh_size - (int64_t)b->sections[b->text_section].sh_size;
    const int64_t fields = ((int64_t)c.shorter - (int64_t)c.longer) * 3;
    puts("functions\tmoved_fns\tmoved_items\tcode\tnegative\tchanged\tshorter\tlonger\tfield_bytes\tbranch_bytes\tother_bytes\ttext_saved"
         "\tshorter_Ir\tlonger_Ir\tbase_long_Ir\thead_long_Ir\tdiff_insns\tabs_diff_Ir");
    printf("%u\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%ld\t%ld\t%ld\t%ld",
           a->funcs.count, c.fns, c.moved, c.code, c.refs, c.changed, c.shorter, c.longer, fields, c.branches,
           text - fields - c.branches, text);
    if (argc == 9)
    {
        printf("\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n", c.shorter_ir, c.longer_ir, c.a_long, c.b_long, c.diff_ins, c.diff_ir);
    }
    else
    {
        puts("\t-\t-\t-\t-\t-\t-");
    }
    release(&c.b);
    release(&c.a);
    return EXIT_SUCCESS;
}
