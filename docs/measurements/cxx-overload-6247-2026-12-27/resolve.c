// Offline experiment for buster#6247. Input is name lookup, before viability.
// No Clang API, selected declaration or specialization in the three kernels.
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "tape.h"
#include "perf6247.h"

enum
{
    Ok,
    Reject,
    Limit,
    List,
    ParamPack,
    NonType,
    Constraint,
    ReturnSubstitution,
    Pattern,
    NoBinding,
    Object,
    ComplexConversion,
    UserConversion,
    NoMatch,
    Unordered,
    Reasons
};

static const char *reasons[] =
{
    "ok",
    "rejected",
    "size-limit",
    "list-initialization",
    "parameter-pack",
    "non-type-or-template",
    "constraint",
    "return-substitution",
    "dependent-pattern",
    "missing-binding",
    "object",
    "complex-conversion",
    "user-conversion",
    "no-viable",
    "no-unique-best"
};

typedef struct Bound Bound;
struct Bound
{
    Ty vars[MaxVars];
    Ty params[MaxArgs];
    unsigned state;
};

typedef struct Sequence Sequence;
struct Sequence
{
    uint8_t state;
    uint8_t grade[1 + MaxArgs];
};

typedef struct Answer Answer;
struct Answer
{
    unsigned state;
    uint32_t winner;
    Ty vars[MaxVars];
};

typedef struct Tape Tape;
struct Tape
{
    const char *prefix;
    Header h;
    Call *calls;
    Candidate *candidates;
    Ty *terms;
    TapeType *types;
    uint32_t *rows;
    unsigned n;
    Bound *bound;
    Sequence *seq;
    Answer *result;
    Answer *split;
};

static Ty bare(Ty t)
{
    return t & ~((1u << Shift) - 1);
}

static Ty decay(const TapeType *types, Ty t)
{
    const TapeType *info = &types[t >> Shift];
    return info->kind == Array ? info->pointer[t & Cv] : bare(t);
}

// Deduce one type variable. A reused variable must agree with the first binding.
// Explicit arguments are substituted without re-deducing them. References collapse.
static unsigned bind_type(Ty *slot, Ty pattern, Ty value, bool explicit_type, Ty *param)
{
    unsigned state = Ok;
    if (!explicit_type)
    {
        value &= ~(pattern & Cv);
        if (!*slot)
        {
            *slot = value;
        }
        else if (*slot != value)
        {
            state = Reject;
        }
    }
    Ty type = *slot;
    if (!(type & Ref))
    {
        type |= pattern & (Cv | Ref);
    }
    else if (pattern & Lref)
    {
        type = (type & ~Rref) | Lref;
    }
    *param = type;
    return state;
}

static unsigned deduce_one(const TapeType *types, Ty p, Ty a, unsigned fixed, Bound *b, Ty *param)
{
    unsigned state = Ok;
    const TapeType *pt = &types[p >> Shift];
    Ty value = p & Ref ? a & ~(Ref | Zero) : decay(types, a);
    const TapeType *at = &types[value >> Shift];
    *param = p;
    if (pt->kind == Variable)
    {
        if ((p & (Cv | Ref)) == Rref && (a & Lref))
        {
            value |= Lref;
        }
        state = bind_type(&b->vars[pt->var], p, value, pt->var < fixed, param);
    }
    else if (pt->kind == Pointer)
    {
        const TapeType *sub = &types[pt->element >> Shift];
        if (sub->kind == Variable)
        {
            unsigned v = sub->var;
            if (at->kind != Pointer && v >= fixed)
            {
                state = Reject;
            }
            else
            {
                Ty elem;
                state = bind_type(&b->vars[v], pt->element, at->element, v < fixed, &elem);
                Ty pointer = types[elem >> Shift].pointer[elem & Cv];
                *param = pointer | (p & (Cv | Ref));
                if (state == Ok && (!pointer || (elem & Ref)))
                {
                    state = Pattern;
                }
            }
        }
        else if (sub->kind == Dependent || sub->kind == Pointer)
        {
            state = Pattern;
        }
    }
    else if (pt->kind == Dependent)
    {
        const TapeType *sub = &types[pt->element >> Shift];
        state = Pattern;
        if (pt->head && at->kind != Dependent && pt->head != at->head && !at->bases)
        {
            state = Reject;
        }
        else if (pt->head && pt->head == at->head && sub->kind == Variable && at->element && sub->var >= fixed)
        {
            Ty elem;
            state = bind_type(&b->vars[sub->var], pt->element, at->element, false, &elem);
            if (elem != at->element)
            {
                state = Reject;
            }
            *param = bare(value) | (p & (Cv | Ref));
        }
    }
    return state;
}

static void deduce(const Tape *t, const Call *c, Bound *out)
{
    const Ty *args = t->terms + c->args;
    for (unsigned j = 0; j < c->count; ++j)
    {
        const Candidate *d = t->candidates + c->first + j;
        Bound *b = out + j;
        unsigned state = Ok;
        if (c->argc < d->least || (c->argc > d->count && !(d->flags & (Pack | Ellipsis))))
        {
            state = Reject;
        }
        else if (c->explicit_count && !(d->flags & Template))
        {
            state = Reject;
        }
        else if (d->flags & Pack)
        {
            state = ParamPack;
        }
        else if (d->flags & OtherParam)
        {
            state = NonType;
        }
        else if (d->flags & Restricted)
        {
            state = Constraint;
        }
        else if (d->flags & Template)
        {
            if (d->vars > MaxVars)
            {
                state = Limit;
            }
            else if (c->explicit_count > d->vars)
            {
                state = Reject;
            }
            else
            {
                memset(b->vars, 0, sizeof(b->vars));
                for (unsigned i = 0; i < c->explicit_count; ++i)
                {
                    b->vars[i] = args[c->argc + i];
                    if (!b->vars[i])
                    {
                        state = NonType;
                    }
                }
                for (unsigned i = 0; state == Ok && i < c->argc && i < d->count; ++i)
                {
                    state = deduce_one(t->types, t->terms[d->params + i], args[i], c->explicit_count, b, &b->params[i]);
                }
                for (unsigned i = 0; state == Ok && i < d->vars; ++i)
                {
                    if (!b->vars[i])
                    {
                        state = NoBinding;
                    }
                }
            }
        }
        b->state = state;
    }
}

enum
{
    Exact,
    ReferenceCv,
    ByValue,
    Qualify,
    Promotion,
    Conversion,
    PointerBool,
    User,
    Varargs,
    Unknown,
    Invalid
};

static unsigned standard(const TapeType *types, Ty a, Ty p)
{
    const bool lv = (a & Lref) != 0;
    const bool same = bare(a) == bare(p);
    const Ty value = same && (p & Ref) ? bare(a) : decay(types, a);
    const TapeType *src = &types[value >> Shift];
    const TapeType *dst = &types[p >> Shift];
    unsigned grade = Unknown;
    if ((p & Lref) && ((p & Cv) != Const) && (!lv || !same))
    {
        grade = lv && src->kind == Record && !same ? Unknown : Invalid;
    }
    else if (same && (p & Ref) && (((a & Cv) & ~p) || ((p & Rref) && lv)))
    {
        grade = Invalid;
    }
    else if (value == bare(p))
    {
        grade = !(p & Ref) ? ByValue : ((p & Cv) != (a & Cv) || (!lv && (p & Lref))) ? ReferenceCv : Exact;
    }
    else if (src->kind == Dependent || dst->kind == Dependent || src->kind == Variable || dst->kind == Variable)
    {
        grade = Unknown;
    }
    else if (src->kind == Record || dst->kind == Record)
    {
        // A user conversion can lose to a standard sequence but cannot win here.
        grade = src->kind == Record && src->bases && dst->kind == Record ? Unknown : User;
    }
    else if (dst->kind == Pointer && ((a & Zero) || src->kind == Nullptr))
    {
        grade = Conversion;
    }
    else if (src->kind == Pointer && dst->kind == Pointer)
    {
        Ty from = src->element;
        Ty to = dst->element;
        if ((from & Cv) & ~to)
        {
            grade = Invalid;
        }
        else if (bare(from) == bare(to))
        {
            grade = Qualify;
        }
        else if (types[to >> Shift].kind == Void)
        {
            grade = Conversion;
        }
        else if (types[from >> Shift].kind != Record && types[from >> Shift].kind != Pointer)
        {
            grade = Invalid;
        }
    }
    else if (src->kind == Pointer && dst->kind == Boolean)
    {
        grade = PointerBool;
    }
    else if (src->kind >= Boolean && src->kind <= Real && dst->kind >= Boolean && dst->kind <= Real)
    {
        bool promote = (src->kind <= SmallInt && dst->kind == Int) || (src->kind == Float && dst->kind == Double);
        grade = promote ? Promotion : Conversion;
    }
    else if (src->kind != Opaque && dst->kind != Opaque)
    {
        grade = Invalid;
    }
    return grade;
}

static void convert(const Tape *t, const Call *c, const Bound *b, Sequence *out)
{
    const Ty *args = t->terms + c->args;
    for (unsigned j = 0; j < c->count; ++j)
    {
        const Candidate *d = t->candidates + c->first + j;
        Sequence *s = out + j;
        unsigned state = b[j].state;
        if (state == Ok)
        {
            s->grade[0] = Exact;
            if (d->flags & Method)
            {
                Ty a = c->object;
                Ty p = d->object;
                if (!a)
                {
                    state = Object;
                }
                else if (((a & Cv) & ~p) || ((p & Rref) && (a & Lref)) || ((p & Lref) && !(p & Const) && !(a & Lref)))
                {
                    state = Reject;
                }
                s->grade[0] = (a & Cv) == (p & Cv) ? Exact : Qualify;
            }
            const Ty *params = d->flags & Template ? b[j].params : t->terms + d->params;
            for (unsigned i = 0; state == Ok && i < c->argc; ++i)
            {
                unsigned grade = i < d->count ? standard(t->types, args[i], params[i]) : Varargs;
                s->grade[i + 1] = grade;
                if (grade == Invalid)
                {
                    state = Reject;
                }
                else if (grade == Unknown)
                {
                    state = ComplexConversion;
                }
            }
        }
        s->state = state;
    }
}

// Better on some argument and worse on none. Only break a tie if all
// sequences are equal. Crossing sequences are incomparable, never summed.
static bool better(const Candidate *d, const Sequence *s, unsigned argc, unsigned a, unsigned b)
{
    bool less = false;
    bool more = false;
    for (unsigned i = 0; i <= argc; ++i)
    {
        unsigned x = s[a].grade[i];
        unsigned y = s[b].grade[i];
        // A cv tie-break between reference bindings does not apply
        // between a reference and an equally good by-value parameter.
        bool tied = (x == ByValue && y < ByValue) || (y == ByValue && x < ByValue);
        less |= !tied && x < y;
        more |= !tied && x > y;
    }
    bool ordinary = !(d[a].flags & Template) && (d[b].flags & Template);
    return !more && (less || ordinary);
}

static void rank(const Tape *t, const Call *c, const Bound *b, const Sequence *s, Answer *result)
{
    const Candidate *d = t->candidates + c->first;
    unsigned state = Ok;
    unsigned best = c->count;
    for (unsigned i = 0; i < c->count; ++i)
    {
        if (s[i].state == Ok)
        {
            if (best == c->count || better(d, s, c->argc, i, best))
            {
                best = i;
            }
        }
        else if (s[i].state != Reject && state == Ok)
        {
            state = s[i].state;
        }
    }
    if (state == Ok && best == c->count)
    {
        state = NoMatch;
    }
    // A tournament alone can miss ambiguity. Check the survivor against
    // all alternatives, including earlier incomparable candidates.
    for (unsigned i = 0; state == Ok && i < c->count; ++i)
    {
        if (i != best && s[i].state == Ok)
        {
            if (d[best].flags & ReturnCheck)
            {
                state = ReturnSubstitution;
            }
            else if (!better(d, s, c->argc, best, i))
            {
                state = Unordered;
            }
        }
    }
    if (state == Ok)
    {
        for (unsigned i = 1; i <= c->argc; ++i)
        {
            if (s[best].grade[i] == User)
            {
                state = UserConversion;
            }
        }
        result->winner = c->first + best;
        if (d[best].flags & Template)
        {
            memcpy(result->vars, b[best].vars, sizeof(result->vars));
        }
    }
    result->state = state;
}

static void deduce_all(void *ctx)
{
    Tape *t = ctx;
    for (unsigned i = 0; i < t->n; ++i)
    {
        const Call *c = &t->calls[t->rows[i]];
        deduce(t, c, t->bound + c->first);
    }
}

static void convert_all(void *ctx)
{
    Tape *t = ctx;
    for (unsigned i = 0; i < t->n; ++i)
    {
        const Call *c = &t->calls[t->rows[i]];
        convert(t, c, t->bound + c->first, t->seq + c->first);
    }
}

static void rank_all(void *ctx)
{
    Tape *t = ctx;
    for (unsigned i = 0; i < t->n; ++i)
    {
        unsigned row = t->rows[i];
        const Call *c = &t->calls[row];
        rank(t, c, t->bound + c->first, t->seq + c->first, t->split + row);
    }
}

static void resolve_all(void *ctx)
{
    Tape *t = ctx;
    Bound b[MaxSet];
    Sequence s[MaxSet];
    for (unsigned i = 0; i < t->n; ++i)
    {
        unsigned row = t->rows[i];
        const Call *c = &t->calls[row];
        deduce(t, c, b);
        convert(t, c, b, s);
        rank(t, c, b, s, t->result + row);
    }
}

static FILE *open_data(const Tape *t, const char *suffix, const char *mode)
{
    char path[4096];
    int n = snprintf(path, sizeof(path), "%s.%s", t->prefix, suffix);
    if (n < 0 || (size_t)n >= sizeof(path))
    {
        errx(1, "bad path");
    }
    FILE *f = fopen(path, mode);
    if (!f)
    {
        err(1, "%s", path);
    }
    return f;
}

static void finish(FILE *f)
{
    if (ferror(f) || fclose(f))
    {
        err(1, "file error");
    }
}

static void *storage(FILE *f, size_t count, size_t bytes)
{
    void *p = calloc(count + 1, bytes);
    if (!p || (f && fread(p, bytes, count, f) != count))
    {
        errx(1, "invalid or too large tape");
    }
    // Prefault scratch without running any overload code.
    if (!f)
    {
        for (size_t i = 0; i < bytes * (count + 1); i += 4096)
        {
            ((volatile char *)p)[i] = 0;
        }
    }
    return p;
}

static void require(bool test)
{
    if (!test)
    {
        errx(1, "bad tape or selection");
    }
}

static void load(Tape *t, bool timing)
{
    FILE *f = open_data(t, "bin", "rb");
    Header h;
    require(fread(&h, sizeof h, 1, f) == 1 && h.magic == Magic && h.calls && h.types);
    t->h = h;
    t->calls = storage(f, h.calls, sizeof(Call));
    t->candidates = storage(f, h.candidates, sizeof(Candidate));
    t->terms = storage(f, h.terms, sizeof(Ty));
    t->types = storage(f, h.types, sizeof(TapeType));
    require(fgetc(f) == EOF);
    finish(f);

    for (unsigned i = 0; i < h.terms; ++i)
    {
        require((t->terms[i] >> Shift) < h.types);
    }
    for (unsigned i = 0; i < h.types; ++i)
    {
        const TapeType *p = t->types + i;
        require((p->element >> Shift) < h.types && (p->kind != Variable || p->var < MaxVars));
        for (unsigned cv = 0; cv < 4; ++cv)
        {
            require((p->pointer[cv] >> Shift) < h.types);
        }
    }
    for (unsigned i = 0; i < h.candidates; ++i)
    {
        const Candidate *p = t->candidates + i;
        require(p->id && (uint64_t)p->params + p->count <= h.terms);
    }
    t->rows = storage(NULL, h.calls, sizeof(uint32_t));
    t->result = storage(NULL, h.calls, sizeof(Answer));
    t->split = storage(NULL, h.calls, sizeof(Answer));
    t->bound = storage(NULL, h.candidates, sizeof(Bound));
    t->seq = storage(NULL, h.candidates, sizeof(Sequence));
    const char *group = getenv("BUSTER_GROUP");
    require(!group || !strcmp(group, "multi") || !strcmp(group, "deduction") || !strcmp(group, "attempt"));
    FILE *selection = timing ? open_data(t, group ? group : "mask", "rb") : NULL;
    for (unsigned i = 0; i < h.calls; ++i)
    {
        const Call *c = &t->calls[i];
        require(c->count && (uint64_t)c->first + c->count <= h.candidates && (uint64_t)c->args + c->argc + c->explicit_count <= h.terms);
        unsigned skip = c->argc > MaxArgs || c->count > MaxSet ? Limit : c->list ? List : Ok;
        int take = selection ? fgetc(selection) : !skip;
        require(take == 0 || (take == 1 && !skip));
        if (take)
        {
            t->rows[t->n++] = i;
        }
        t->result[i].state = skip;
    }
    if (selection)
    {
        require(fgetc(selection) == EOF && t->n);
        finish(selection);
    }
}

static void compare(Tape *t)
{
    for (unsigned i = 0; i < t->n; ++i)
    {
        unsigned row = t->rows[i];
        Answer *a = t->result + row;
        Answer *b = t->split + row;
        if (a->state != b->state || (a->state == Ok && (a->winner != b->winner || memcmp(a->vars, b->vars, sizeof(a->vars)))))
        {
            errx(1, "stage mismatch at %u", row + 1);
        }
    }
}

// Read answers only after resolving. A mismatch fails the experiment, never
// changes a call's classification. Check every type argument of every winner.
static void oracle(Tape *t, bool timing)
{
    FILE *ref = open_data(t, "ref", "r");
    FILE *types = open_data(t, "types", "r");
    unsigned next = 0;
    unsigned bad = 0;
    const char *group = getenv("BUSTER_GROUP");
    bool attempts = timing && group && !strcmp(group, "attempt");
    FILE *known = attempts ? open_data(t, "mask", "rb") : NULL;
    char line[8192];
    for (unsigned row = 0; row < t->h.calls; ++row)
    {
        unsigned call;
        unsigned expected;
        require(fscanf(ref, "%u%u", &call, &expected) == 2 && call == row + 1 && expected);
        require(fgets(line, sizeof(line), types) && strchr(line, '\n'));
        int supported = attempts ? fgetc(known) : 1;
        if (next < t->n && t->rows[next] == row)
        {
            ++next;
            Answer *a = &t->result[row];
            if (attempts)
            {
                require((a->state == Ok) == supported);
            }
            if (a->state == Ok)
            {
                const Candidate *winner = &t->candidates[a->winner];
                char actual[128];
                int n = snprintf(actual, sizeof(actual), "%u", row + 1);
                for (unsigned i = 0; i < winner->vars; ++i)
                {
                    n += snprintf(actual + n, sizeof(actual) - n, "\t%u", a->vars[i]);
                }
                strcpy(actual + n, "\n");
                if (winner->id != expected || strcmp(actual, line))
                {
                    fprintf(stderr, "%s row %u got %u expected %u types %sClang %s", t->prefix, row + 1, winner->id, expected, actual, line);
                    ++bad;
                }
            }
            else if (timing && !attempts)
            {
                errx(1, "unsupported row %u selected", row + 1);
            }
        }
    }
    require(next == t->n && fgetc(types) == EOF && fgetc(ref) == '\n' && fgetc(ref) == EOF);
    finish(types);
    finish(ref);
    if (known)
    {
        finish(known);
    }
    if (bad)
    {
        errx(1, "%u wrong answers", bad);
    }
}

// For a measured single pass, complete its dataflow only after counting.
// Independently verify the other path, including the deduced types.
static void verify(void *ctx)
{
    Tape *t = ctx;
    const char *stage = getenv("BUSTER_PASS");
    if (stage)
    {
        if (!strcmp(stage, "all"))
        {
            deduce_all(t);
        }
        if (strcmp(stage, "rank") && strcmp(stage, "convert"))
        {
            convert_all(t);
        }
        if (strcmp(stage, "rank"))
        {
            rank_all(t);
        }
        if (strcmp(stage, "all"))
        {
            resolve_all(t);
        }
    }
    compare(t);
    oracle(t, true);
}

static void check(Tape *t)
{
    resolve_all(t);
    deduce_all(t);
    convert_all(t);
    rank_all(t);
    compare(t);
    FILE *result = open_data(t, "got", "w");
    FILE *mask = open_data(t, "mask", "wb");
    FILE *detail = open_data(t, "detail", "w");
    FILE *multi = open_data(t, "multi", "wb");
    FILE *deduction = open_data(t, "deduction", "wb");
    FILE *attempt = open_data(t, "attempt", "wb");
    unsigned answered = 0;
    for (unsigned row = 0; row < t->h.calls; ++row)
    {
        const Call *c = &t->calls[row];
        const Answer *a = &t->result[row];
        bool ok = a->state == Ok;
        unsigned id = ok ? t->candidates[a->winner].id : 0;
        fprintf(result, "%u\t%u\t%s\n", row + 1, id, reasons[a->state]);
        fputc(ok, mask);
        unsigned viable = 0;
        unsigned templates = 0;
        unsigned tried = 0;
        unsigned fit = 0;
        unsigned promotions = 0;
        for (unsigned j = c->first; j < c->first + c->count; ++j)
        {
            const Candidate *p = t->candidates + j;
            bool arity = c->argc >= p->least && (c->argc <= p->count || (p->flags & (Pack | Ellipsis)));
            fit += arity;
            templates += !!(p->flags & Template);
            tried += arity && (p->flags & Template) && !(p->flags & (OtherParam | Restricted | Pack)) && p->vars > c->explicit_count;
            if (ok && t->seq[j].state == Ok)
            {
                bool possible_user = false;
                for (unsigned i = 1; i <= c->argc; ++i)
                {
                    unsigned grade = t->seq[j].grade[i];
                    promotions += grade >= Promotion && grade < User;
                    possible_user |= grade == User;
                }
                viable += !possible_user;
            }
        }
        fputc(ok && fit > 1, multi);
        fputc(ok && tried, deduction);
        fputc(c->argc <= MaxArgs && c->count <= MaxSet && !c->list, attempt);
        unsigned vars = ok ? t->candidates[a->winner].vars : 0;
        unsigned inferred = vars > c->explicit_count ? vars - c->explicit_count : 0;
        fprintf(detail, "%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%s\n",
                row + 1, c->kind, c->count, fit, templates, tried, viable, promotions, vars, inferred, reasons[a->state]);
        answered += ok;
    }
    finish(result);
    finish(detail);
    finish(mask);
    finish(multi);
    finish(deduction);
    finish(attempt);
    oracle(t, false);
    require(answered);
}

int main(int argc, char **argv)
{
    if (argc != 3 || (strcmp(argv[1], "check") && strcmp(argv[1], "time")))
    {
        errx(1, "usage: resolve check|time UNIT (in the tape directory)");
    }
    Tape t = {.prefix = argv[2]};
    bool timing = !strcmp(argv[1], "time");
    load(&t, timing);
    if (timing)
    {
        const char *pass = getenv("BUSTER_PASS");
        if (!pass || !strcmp(pass, "convert") || !strcmp(pass, "rank"))
        {
            deduce_all(&t);
        }
        if (!pass || !strcmp(pass, "rank"))
        {
            convert_all(&t);
        }
        perf6247(t.prefix, t.n, &t, deduce_all, convert_all, rank_all, resolve_all, verify);
    }
    else
    {
        check(&t);
    }
    free(t.rows);
    free(t.result);
    free(t.split);
    free(t.bound);
    free(t.seq);
    free(t.types);
    free(t.calls);
    free(t.candidates);
    free(t.terms);
    return 0;
}
