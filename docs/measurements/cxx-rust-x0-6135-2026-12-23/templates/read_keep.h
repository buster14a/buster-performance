// buster#6135, X0.2: the two methods that keep a definition's results. Included by read.c.
//
// Side table: a record for each settled expression and name, found by its first token. Reading again takes the record
// and goes on behind it. Template tape: an instantiation goes over the definition's entries, and over a class's member
// types, copying what is settled.

typedef struct Side Side;
struct Side
{
    u32 end;   // the last token
    u32 type;
    u32 decl;
    u32 first; // the definition's entries
    u32 last;
    u32 name;
    u32 scope;
    u8 what;   // 1: an expression, 2: a name
    u8 kind;
    u8 bits;
};
static u32* side_at; // by token
static Side* sides;
static u32 side_count = 1;
static bool taking;  // reading again: the records are used

static inline Side* side_row(u32 token)
{
    if (side_at[token] == 0)
    {
        side_at[token] = side_count++;
        sides[side_at[token]].what = 0;
    }
    return &sides[side_at[token]];
}

// An expression is done. FIRST is where its entries start.
static inline void keep_value(const Ex* e, u32 first)
{
    if (METHOD == METHOD_SIDE && !taking && !muted && !e->waits && !e->value && block != 0)
    {
        Side* const s = side_row(e->begin);
        *s = (Side){ .end = done, .type = e->type, .decl = e->decl, .first = s->what == 1 && s->first < first ? s->first : first, .last = out_count, .what = 1, .kind = e->kind };
    }
}

static inline bool has_value(void)
{
    return METHOD == METHOD_SIDE && taking && side_at[p] != 0 && sides[side_at[p]].what == 1;
}

static inline void take_entries(const Side* s)
{
    const u32 n = s->last - s->first;
    for (u32 i = 0; i < n; i += 16)
    {
        const __mmask16 m = n - i >= 16u ? 0xffffu : (__mmask16)((1u << (n - i)) - 1u);
        _mm_mask_storeu_epi8(out_op + out_count + i, m, _mm_maskz_loadu_epi8(m, out_op + s->first + i));
        _mm512_mask_storeu_epi32(out_type + out_count + i, m, _mm512_maskz_loadu_epi32(m, out_type + s->first + i));
        _mm512_mask_storeu_epi32(out_arg + out_count + i, m, _mm512_maskz_loadu_epi32(m, out_arg + s->first + i));
    }
    out_count += muted ? 0u : n; // a trial read writes nothing
    done = s->end;
    jump(s->end + 1u);
}

static inline Ex take_value(void)
{
    const Side* const s = &sides[side_at[p]];
    const Ex e = { .begin = p, .type = s->type, .decl = s->decl, .kind = s->kind };
    take_entries(s);
    return e;
}

static inline void keep_name(const Name* n, u32 first)
{
    if (METHOD == METHOD_SIDE && !taking && !muted && block != 0 && !n->waits && !n->args_wait && n->kind != N_NONE && (n->type == 0 || !waits(n->type)) && k != K_GT)
    {
        Side* const s = side_row(n->begin);
        *s = (Side){ .end = done, .type = n->type, .decl = n->decl, .name = n->name, .scope = n->scope, .first = first, .last = out_count, .what = 2, .kind = n->kind,
                     .bits = (u8)(n->args | (n->qualified << 1) | (n->member << 2) | (n->foreign << 3)) };
    }
}

static inline bool has_name(void)
{
    return METHOD == METHOD_SIDE && taking && side_at[p] != 0 && sides[side_at[p]].what == 2;
}

static inline Name take_name(void)
{
    const Side* const s = &sides[side_at[p]];
    const Name n = { .begin = p, .kind = s->kind, .type = s->type, .decl = s->decl, .name = s->name, .scope = s->scope, .pos = s->end, .args = s->bits & 1u, .qualified = (s->bits >> 1) & 1u,
                     .member = (s->bits >> 2) & 1u, .foreign = (s->bits >> 3) & 1u };
    take_entries(s);
    return n;
}

// ---------------------------------------------------------------------------
// The template tape
// ---------------------------------------------------------------------------

static u32* kept_types; // every class template's members' types
static u32 kept_count;
static u32* made_types; // the instances'
static u32 made_count;
static u32* todo;       // entries that wait, for the work that needs the arguments
static u32 todo_count;

static void close_members(u32 own, u32 before)
{
    const u32 n = member_count - before;
    memcpy(kept_types + kept_count, member_types + before, 4u * (size_t)n);
    class_bodies[own].kept = kept_count;
    class_bodies[own].members = n;
    TRACE_RANGE(2, kept_count, kept_count + n);
    kept_count += n;
    member_count = before;
}

// Arguments for a type: a class's own parameters stand for these rows.
typedef struct Args Args;
struct Args
{
    u32 base;   // rows of four made-up classes, the instance's own
    u32 self;   // the instance's own type
    u32 cls;    // the pattern
    u32 depth;
    bool same;  // the parameters stand for themselves: gives the pattern's own rows, to check the method
};
static u32 substitute(u32 t, const Args* a);
static u32 memo_epoch;
#if PAUSE
static u32 memo_last;
#endif
static u32 filled; // entries whose value an instance gave

// What waits only for its value, the type being settled: a parameter's argument, a member of the instance's own class, the
// size of an argument. Reading again does this on its way, so a copy has to do it too. What waits for its type is left out
// here as everywhere: it needs lookup and overloads, which are the same work in every method.
static void fill_entries(u32 from, const Args* a)
{
#if PAUSE
    memo_last += 1;
    memo_epoch = memo_last;
#else
    memo_epoch += 1;
#endif
    for (u32 i = from; i < todo_count; i += 1)
    {
        const u32 j = todo[i];
        const u32 type = out_type[j];
        if (type != 0 && !waits(type))
        {
            const u8 op = out_op[j] & 0x7fu;
            const u32 arg = out_arg[j];
            u8 new_op = op;
            u32 new_arg = arg;
            if ((op == O_NAME || op == O_MEMBER) && arg < decl_count)
            {
                const Decl* const d = &decls[arg];
                if (d->kind == D_TPARM_VALUE)
                {
                    new_op = O_CONST;
                    new_arg = a->base + (((d->inner >> 16) + d->inner - 1u) & 3u);
                }
                else if (scopes[d->scope].kind == S_CLASS)
                {
                    // The instance's members stand in the pattern's order.
                    new_arg = a->self + arg - scopes[d->scope].decl;
                }
            }
            else if (op == O_SIZEOF)
            {
                new_arg = substitute(arg, a);
            }
            if (!a->same)
            {
                out_op[j] = new_op;
                out_arg[j] = new_arg;
            }
            filled += 1;
        }
    }
}

// The definition's entries, copied. Those that wait are listed, and what is known of them filled in.
static void copy_entries(const Body* b, const Args* a)
{
    const u32 first_todo = todo_count;
    const u32 n = b->entries;
    const u32 from = b->entry;
    const u32 to = out_count;
    TRACE_RANGE(1, from, from + n);
    const __m512i count = _mm512_set_epi32(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
    for (u32 i = 0; i < n; i += 64)
    {
        const u32 left = n - i;
        const u64 m = left >= 64u ? ~UINT64_C(0) : (UINT64_C(1) << left) - 1u;
        const __m512i op = _mm512_maskz_loadu_epi8(m, out_op + from + i);
        const u64 wait = _mm512_movepi8_mask(op);
        _mm512_mask_storeu_epi8(out_op + to + i, m, op);
        for (u32 q = 0; q < 64u && q < left; q += 16)
        {
            const __mmask16 mq = (__mmask16)(m >> q);
            const __mmask16 wq = (__mmask16)(wait >> q);
            _mm512_mask_storeu_epi32(out_type + to + i + q, mq, _mm512_maskz_loadu_epi32(mq, out_type + from + i + q));
            _mm512_mask_storeu_epi32(out_arg + to + i + q, mq, _mm512_maskz_loadu_epi32(mq, out_arg + from + i + q));
            _mm512_mask_compressstoreu_epi32(todo + todo_count, wq, _mm512_add_epi32(count, _mm512_set1_epi32((int)(to + i + q))));
            todo_count += (u32)__builtin_popcount(wq);
        }
    }
    out_count += n;
    fill_entries(first_todo, a);
}

static u64* memo; // a type row's substitute, with the instance that it is for

static u32 substitute(u32 t, const Args* a)
{
    u32 r = t;
    if (waits(t))
    {
        const u64 m = memo[t];
        if ((u32)(m >> 32) == memo_epoch)
        {
            r = (u32)m;
        }
        else
        {
            const Type x = types[t];
            switch (x.op)
            {
                case T_TPARM: r = a->same || (x.a >> 16) > a->depth ? t : a->base + (((x.a >> 16) + x.a - 1u) & 3u); break;
                case T_POINTER: case T_LREF: case T_RREF: case T_CV: case T_PACK: case T_ARRAY:
                {
                    const u32 y = substitute(x.a, a);
                    r = make_type(x.op, x.extra, y, x.b, waits(y) || (a->same && x.op == T_ARRAY));
                    break;
                }
                case T_FUNC: case T_LIST: case T_MEMBER_POINTER:
                {
                    const u32 y = x.a != 0 ? substitute(x.a, a) : 0;
                    const u32 z = x.b != 0 ? substitute(x.b, a) : 0;
                    r = make_type(x.op, x.extra, y, z, (y != 0 && waits(y)) || (z != 0 && waits(z)));
                    break;
                }
                case T_SPEC:
                {
                    const u32 y = x.b != 0 ? substitute(x.b, a) : 0;
                    r = make_type(T_SPEC, x.extra, x.a, y, a->same || (y != 0 && waits(y)));
                    break;
                }
                case T_MEMBER_NAME:
                {
                    const u32 y = x.a != 0 ? substitute(x.a, a) : 0;
                    r = make_type(T_MEMBER_NAME, x.extra, y, x.b, a->same || (y != 0 && waits(y)));
                    break;
                }
                case T_CLASS: case T_ENUM_TYPE: r = a->same ? t : x.a == a->cls ? a->self : make_type(x.op, 1, x.a, a->self, false); break;
                // An expression inside a type: the same work for every method, left out.
                default: r = a->same ? t : make_type(x.op, x.extra, x.a, a->self, false); break;
            }
            memo[t] = ((u64)memo_epoch << 32) | r;
        }
    }
    return r;
}

#if PAUSE
static u32 pause_member = UINT32_MAX; // the member in front of which another instance is made
static __attribute__((noinline)) void pause_copy(void);
#endif

static void copy_members(const ClassBody* c, const Args* a)
{
#if PAUSE
    memo_last += 1;
    memo_epoch = memo_last;
    const u32 epoch = memo_epoch;
    const u32 stop = pause_member;
    TRACE_RANGE(2, c->kept, c->kept + c->members);
    u32* const out = made_types + made_count;
    made_count += c->members;
    for (u32 i = 0; i < c->members; i += 1)
    {
        if (UNLIKELY(i == stop))
        {
            pause_copy();
            memo_epoch = epoch;
        }
        out[i] = substitute(kept_types[c->kept + i], a);
    }
    return;
#endif
    memo_epoch += 1;
    const u32* const from = kept_types + c->kept;
    u32* const to = made_types + made_count;
    TRACE_RANGE(2, c->kept, c->kept + c->members);
    for (u32 i = 0; i < c->members; i += 1)
    {
        to[i] = substitute(from[i], a);
    }
    made_count += c->members;
}
