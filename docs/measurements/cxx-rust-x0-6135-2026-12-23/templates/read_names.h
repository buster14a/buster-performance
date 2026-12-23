// buster#6135, X0.2: reading names, types and declarators. Included by read.c.

// The reader's place: P is the current token and K its kind, or what is left of a split >>.
static u32 p;
static u8 k;
static u32 done; // the last token used
static u32 angle; // inside template arguments, where > ends an expression
static u32 here;  // the scope whose names are visible, besides the locals
#if PAUSE
typedef u64 Local;     // the reading that declared it, above the declaration: a paused body's names aren't seen
#else
typedef u32 Local;
#endif
static Local* local;   // a name's innermost local declaration
static struct { u32 name; Local was; }* undo;
static u32 undo_count;
static u32 limit = UINT32_MAX; // declarations from this token on aren't seen (binding late)
static u32 class_name; // the class being read, for its constructors
static u32 block; // reading a body
static u32 unfound; // names that nothing declares
static u32 refused;
static u32 lambda_depth;

#if PAUSE
// X0.5: every PAUSE_EVERYth lookup, the reader stops, something else is read, and it goes on (read_pause.h).
static u32 level;
static u32 pause_left = UINT32_MAX;
static u32 lookups;
static __attribute__((noinline)) void pause_reader(void);

static inline u32 local_of(u32 name)
{
    const u64 x = local[name];
    return (u32)(x >> 32) == level ? (u32)x : 0u;
}

static inline Local local_row(u32 id)
{
    return ((u64)level << 32) | id;
}
#else
static inline u32 local_of(u32 name)
{
    return local[name];
}

static inline Local local_row(u32 id)
{
    return id;
}
#endif

typedef struct Body Body;
struct Body
{
    u32 decl;
    u32 begin; // ':', '{' or try
    u32 end;
    u32 scope;
    u32 tparm; // the template parameters of its own headers
    u32 parm;
    u16 tparms;
    u16 parms;
    u32 cls; // the class it is a member of, for `this`
    u32 entry;   // the template tape's and the side table's method: its definition's entries
    u32 entries;
    u8 waits;
};
static Body* bodies;
static u32 body_count;

typedef struct ClassBody ClassBody;
struct ClassBody
{
    u32 decl;
    u32 head;  // ':' or '{'
    u32 begin; // '{'
    u32 end;
    u32 scope;
    u32 parent;
    u32 inside; // tokens of the functions and initializers in it, which its members' declarations don't need
    u32 kept;   // the template tape's method: its members' types
    u32 members;
    u8 waits;
};
static ClassBody* class_bodies;
static u32 class_body_count;

static jmp_buf giveup;

__attribute__((noreturn)) static COLD void refuse(const char* why)
{
    refused += 1;
    refuse_note(why);
    longjmp(giveup, 1);
}

static inline void next(void)
{
    done = p;
    p += 1;
    k = tk[p];
}

static inline void jump(u32 to)
{
#if TRACE
    trace_range(0, trace_from, p + 1u);
    trace_from = to;
#endif
    p = to;
    k = tk[p];
}

static inline u8 peek(u32 n)
{
    return tk[p + n];
}

// Past the bracket that the current token opens.
static inline void skip_pair(void)
{
    done = td[p];
    jump(td[p] + 1u);
}

static inline void want(u8 kind)
{
    if (UNLIKELY(k != kind))
    {
        refuse(kind == K_SEMI ? "; expected" : kind == K_RPAREN ? ") expected" : kind == K_COLON ? ": expected" : "a token expected");
    }
    next();
}

static void close_angle(void)
{
    if (LIKELY(k == K_GT))
    {
        next();
    }
    else if (k == K_SHR)
    {
        done = p;
        k = K_GT;
    }
    else if (k == K_GE)
    {
        done = p;
        k = K_ASSIGN;
    }
    else if (k == K_SHR_ASSIGN)
    {
        done = p;
        k = K_GE;
    }
    else
    {
        refuse("> expected");
    }
}

static void skip_attributes(void)
{
    bool more = true;
    while (more)
    {
        if (k == K_ATTRIBUTE || k == K_ALIGNAS || k == K_ASM)
        {
            next();
            while (k == K_VOLATILE || k == K_INLINE || k == K_GOTO)
            {
                next();
            }
            skip_pair();
        }
        else if (k == K_LBRACKET && peek(1) == K_LBRACKET)
        {
            skip_pair();
        }
        else if (k == K_EXTENSION)
        {
            next();
        }
        else
        {
            more = false;
        }
    }
}

// ---------------------------------------------------------------------------
// Lookup
// ---------------------------------------------------------------------------

#define CHAIN_MAX 32u
typedef struct Chain Chain;
struct Chain
{
    u32 count;
    u32 scope[CHAIN_MAX];
    u8 stops[CHAIN_MAX]; // a class with a base that waits: a name found further out may be the base's
};
static Chain* chains;
static u32 chain_count = 1;

static void chain_add(Chain* c, u32 s)
{
    bool had = false;
    for (u32 i = 0; i < c->count; i += 1)
    {
        had = had || c->scope[i] == s;
    }
    if (!had && c->count < CHAIN_MAX)
    {
        c->scope[c->count] = s;
        c->stops[c->count] = scopes[s].waiting_base;
        c->count += 1;
        for (u32 l = scopes[s].links; l != 0; l = links[l].next)
        {
            if (links[l].scope != 0)
            {
                chain_add(c, links[l].scope);
            }
        }
    }
}

static COLD u32 make_chain(u32 s)
{
    const u32 id = chain_count++;
    Chain* const c = &chains[id];
    c->count = 0;
    for (u32 at = s; at != 0; at = scopes[at].parent)
    {
        chain_add(c, at);
    }
    return id;
}

// A class or namespace changed: chains made before no longer hold.
static void forget_chains(void)
{
    chain_epoch += 1;
}

static inline const Chain* chain_of(u32 s)
{
    if (UNLIKELY(scopes[s].chain == 0 || chain_made[scopes[s].chain] != chain_epoch))
    {
        scopes[s].chain = make_chain(s);
        chain_made[scopes[s].chain] = chain_epoch;
    }
    return &chains[scopes[s].chain];
}

// The newest declaration that a use may see: those at or behind LIMIT are left out.
static inline u32 seen(u32 d)
{
    while (d != 0 && UNLIKELY(decls[d].pos >= limit) && scopes[decls[d].scope].kind != S_CLASS)
    {
        d = decls[d].prev;
    }
    return d;
}

static inline u32 follow(u32 d)
{
    while (decls[d].kind == D_USING)
    {
        d = decls[d].inner;
    }
    return d;
}

static u32 lookup(u32 name)
{
#if PAUSE
    lookups += 1;
    pause_left -= 1;
    if (UNLIKELY(pause_left == 0))
    {
        pause_reader();
    }
#endif
    u32 d = local_of(name);
#if AHEAD
    // The fourth name from here, in the first three scopes that this one is looked for in.
    const u32 names = (u32)_mm256_cmpeq_epi8_mask(_mm256_loadu_si256((const __m256i*)(tk + p + 1u)), _mm256_set1_epi8(K_IDENT));
    const u32 fourth = _pdep_u32(8u, names);
    if (fourth != 0)
    {
        const u32 n = td[p + 1u + _tzcnt_u32(fourth)];
        const Chain* const ahead = chain_of(here);
        _mm_prefetch((const char*)&local[n], _MM_HINT_T0);
        for (u32 i = 0; i < 3u && i < ahead->count; i += 1)
        {
            _mm_prefetch((const char*)&syms[sym_hash(((u64)ahead->scope[i] << 32) | n)], _MM_HINT_T0);
        }
    }
#endif
    if (d == 0)
    {
        const Chain* const c = chain_of(here);
        for (u32 i = 0; d == 0 && i < c->count; i += 1)
        {
            d = seen(find_in(c->scope[i], name));
        }
    }
    return follow(d);
}

// A member of a class or of its settled bases. *OPEN tells whether a base that waits may have it too.
static u32 find_member(u32 scope, u32 name, bool* open)
{
    u32 d = find_in(scope, name);
    if (d == 0)
    {
        *open = *open || scopes[scope].waiting_base;
        for (u32 l = scopes[scope].links; d == 0 && l != 0; l = links[l].next)
        {
            if (links[l].scope != 0)
            {
                d = find_member(links[l].scope, name, open);
            }
        }
    }
    return d == 0 ? 0 : follow(d);
}

static bool names_value(u32 d)
{
    const u8 kind = decls[d].kind;
    return kind == D_VAR || kind == D_FIELD || kind == D_FUNC || kind == D_PARAM || kind == D_ENUMERATOR || kind == D_TPARM_VALUE;
}

// A name in front of ::, past the values that hide it.
static u32 lookup_scope_name(u32 name)
{
    const Chain* const c = chain_of(here);
    u32 result = 0;
    for (u32 i = 0; result == 0 && i < c->count; i += 1)
    {
        for (u32 d = seen(find_in(c->scope[i], name)); result == 0 && d != 0; d = decls[d].prev)
        {
            result = names_value(follow(d)) ? 0 : follow(d);
        }
    }
    return result;
}

static void bind_local(u32 id)
{
    const u32 name = decls[id].name;
    undo[undo_count].name = name;
    undo[undo_count].was = local[name];
    undo_count += 1;
    local[name] = local_row(id);
}

static void unbind(u32 to)
{
    while (undo_count > to)
    {
        undo_count -= 1;
        local[undo[undo_count].name] = undo[undo_count].was;
    }
}

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

typedef struct Spec Spec;
struct Spec
{
    u32 args;
    u32 decl;
    u32 next;
};
static Spec* specs;
static u32 spec_count = 1;

static inline u32 bare(u32 t)
{
    while (types[t].op == T_CV || types[t].op == T_LREF || types[t].op == T_RREF)
    {
        t = types[t].a;
    }
    return t;
}

static inline u32 cv(u32 t)
{
    return t == 0 || types[t].op == T_CV ? t : make_type(T_CV, 0, t, 0, waits(t));
}

static inline u32 pointer_to(u32 t)
{
    return t == 0 ? 0 : make_type(T_POINTER, 0, t, 0, waits(t));
}

// The specialization of a class template that is declared for exactly these arguments.
static u32 find_spec(u32 templ, u32 args)
{
    u32 s = decls[templ].body;
    while (s != 0 && specs[s].args != args)
    {
        s = specs[s].next;
    }
    return s == 0 ? 0 : specs[s].decl;
}

// The scope that names the members of a type, or 0. *KNOWN is false for a specialization whose own members were never
// read: the template's stand in for them, and their types are not to be trusted.
static u32 scope_of(u32 t, bool* known)
{
    t = bare(t);
    u32 result = 0;
    *known = true;
    if (types[t].op == T_CLASS || types[t].op == T_ENUM_TYPE)
    {
        result = decls[types[t].a].inner;
    }
    else if (types[t].op == T_SPEC && decls[types[t].a].kind == D_CLASS)
    {
        const u32 own = find_spec(types[t].a, types[t].b);
        result = waits(t) ? 0 : own != 0 ? decls[own].inner : decls[types[t].a].inner;
        *known = waits(t) || own != 0;
    }
    return result;
}

enum { N_NONE, N_TYPE, N_VALUE, N_TEMPLATE, N_NAMESPACE, N_CONSTRUCTOR };
enum { NF_TYPENAME = 1, NF_DECLARATION = 2, NF_DECLARATOR = 4, NF_HEAD = 8 };

typedef struct Name Name;
struct Name
{
    u8 kind;
    bool waits;     // which declaration it means does
    bool args;      // it has template arguments
    bool args_wait;
    bool qualified;
    bool member;    // an unqualified name that found a class's member
    bool foreign;   // a member of a settled specialization, read from its template
    u32 type;       // N_TYPE
    u32 decl;       // the declaration, a function's newest
    u32 name;
    u32 before;     // the name in front of the last ::
    u32 begin;
    u32 scope;      // the class or namespace that qualifies it
    u32 pos;        // its last name's token
};

static u32 read_type_id(void);
static u32 read_type_after(Name n);
static Ex read_assignment_after(Name n);
static u32 read_template_args(bool* wait);
static Name read_name(u32 flags);
static bool starts_type(void);
static u32 read_decltype(void);

#define NAME_OPERATOR (name_count + 1u)
#define NAME_CONVERSION (name_count + 260u)
#define NAME_DESTRUCTOR (name_count + 261u)
#define NAME_LITERAL (name_count + 262u)
#define NAME_CONSTRUCTOR (name_count + 263u)
#define NAME_EXTRA 300u

// operator..., after the keyword: its number. A conversion's type goes to *TYPE.
static u32 read_operator_name(u32* type)
{
    u32 result = 0;
    *type = 0;
    if (k == K_LPAREN || k == K_LBRACKET)
    {
        result = NAME_OPERATOR + k;
        skip_pair();
    }
    else if (k == K_NEW || k == K_DELETE)
    {
        result = NAME_OPERATOR + k;
        next();
        if (k == K_LBRACKET)
        {
            skip_pair();
        }
    }
    else if (k == K_LIT_STR)
    {
        const bool joined = td[p] != 0;
        next();
        if (!joined)
        {
            next();
        }
        result = NAME_LITERAL;
    }
    else if ((k >= K_COMMA && k < K_KW) || k == K_CO_AWAIT)
    {
        result = NAME_OPERATOR + k;
        next();
    }
    else
    {
        // The type runs to the parameters.
        *type = read_conversion_type();
        result = NAME_CONVERSION;
    }
    return result;
}

static u32 list_of(u32 before, u32 t, bool pack)
{
    return make_type(T_LIST, pack, before, t, (before != 0 && waits(before)) || waits(t));
}

static u32* own_list; // a class template's own parameters as a list of arguments

// Whether ARGS are the template's own parameters, in order: then the type is the class itself.
static inline bool own_args(u32 templ, u32 args)
{
    return args != 0 && args == own_list[templ];
}

// Whether a class is one of those around the current place: only there is it the current instantiation.
static bool encloses(u32 cls)
{
    bool result = false;
    for (u32 s = here; !result && s != 0; s = scopes[s].parent)
    {
        result = scopes[s].kind == S_CLASS && scopes[s].decl == cls;
    }
    return result;
}

// DEFINES: the name may qualify a member's definition, which stands outside its class.
static u32 spec_type(u32 templ, u32 args, bool defines)
{
    const bool wait = (args != 0 && waits(args)) || decls[templ].kind == D_TPARM_TEMPLATE || scopes[decls[templ].scope].waits != 0;
    u32 result = 0;
    if (decls[templ].kind == D_CLASS)
    {
        const u32 own = find_spec(templ, args);
        result = own_args(templ, args) && (defines || encloses(templ)) ? decls[templ].type : own != 0 && (defines || !waits(decls[own].type) || encloses(own)) ? decls[own].type : 0;
    }
    return result != 0 ? result : make_type(T_SPEC, 0, templ, args, wait);
}

static bool any_template(u32 d)
{
    bool result = false;
    for (; d != 0 && !result; d = decls[d].prev)
    {
        result = (decls[follow(d)].flags & F_TEMPLATE) != 0;
    }
    return result;
}

// What a finished name's declaration makes it.
static void settle_name(Name* n, u32 d)
{
    const Decl* const e = &decls[d];
    n->decl = d;
    switch (e->kind)
    {
        case D_NAMESPACE: n->kind = N_NAMESPACE; break;
        case D_CLASS:
        case D_ENUM: n->kind = (e->flags & F_TEMPLATE) != 0 ? N_TEMPLATE : N_TYPE; n->type = e->type; break;
        case D_TYPEDEF: n->kind = N_TYPE; n->type = e->type; break;
        case D_TPARM_TYPE: n->kind = N_TYPE; n->type = e->type; break;
        case D_TPARM_TEMPLATE: n->kind = N_TEMPLATE; n->type = e->type; break;
        case D_USING_WAITS: n->kind = (e->flags & F_USING_TYPE) != 0 ? N_TYPE : N_VALUE; n->type = e->type; n->waits = true; break;
        case D_NONE: n->kind = N_NONE; break;
        default: n->kind = N_VALUE; break;
    }
}

static inline bool has_name(void);
static inline Name take_name(void);
static inline void keep_name(const Name* n, u32 first);
static Name read_name_fresh(u32 flags);

static Name read_name(u32 flags)
{
    Name n;
    if (has_name())
    {
        n = take_name();
    }
    else
    {
        const u32 first = out_count;
        n = read_name_fresh(flags);
        keep_name(&n, first);
    }
    return n;
}

static Name read_name_fresh(u32 flags)
{
    Name n = { .begin = p, .before = UINT32_MAX };
    u32 scope = 0; // the qualifier's scope
    u32 outer = 0; // the qualifier's type
    bool known = true;
    bool more = true;
    if (k == K_SCOPE)
    {
        next();
        scope = 1;
        n.qualified = true;
    }
    else if (k == K_DECLTYPE)
    {
        outer = read_decltype();
        n.kind = N_TYPE;
        n.type = outer;
        n.pos = done;
        more = k == K_SCOPE;
        if (more)
        {
            next();
            n.qualified = true;
            scope = scope_of(outer, &known);
        }
    }
    while (more)
    {
        bool told = false; // the template keyword
        more = false;
        n.scope = scope;
        n.args = false;
        n.args_wait = false;
        n.member = false;
        n.foreign = scope != 0 && !known;
        n.decl = 0;
        if (k == K_TEMPLATE)
        {
            next();
            told = true;
        }
        n.pos = p;
        if (LIKELY(k == K_IDENT))
        {
            const u32 name = td[p];
            u32 d = 0;
            bool open = false;
            n.name = name;
            next();
            if (!n.qualified)
            {
                d = lookup(name);
                if (UNLIKELY(k == K_SCOPE && d != 0 && names_value(d)))
                {
                    d = lookup_scope_name(name);
                }
                n.member = d != 0 && scopes[decls[d].scope].kind == S_CLASS && local_of(name) == 0;
            }
            else if (scope != 0)
            {
                d = scopes[scope].kind == S_CLASS ? find_member(scope, name, &open) : follow(find_qualified(scope, name));
            }
            if (d != 0)
            {
                settle_name(&n, d);
                n.waits = decls[d].kind == D_USING_WAITS;
                if (CAREFUL && body_waits && !n.qualified && n.kind == N_VALUE && local_of(name) != 0 && decls[local_of(name)].kind == D_USING)
                {
                    n.waits = true; // a using-declaration in the body itself
                }
                if (!known && n.kind == N_TYPE && waits(n.type))
                {
                    // A member type of a settled specialization: settled, but not computed here.
                    n.type = make_type(T_MEMBER_NAME, 0, outer, name, false);
                }
            }
            else
            {
                // A member of something that waits, or of a class with a base that waits; or nothing that this prototype found.
                const bool wait = (outer != 0 && waits(outer)) || open;
                n.waits = n.qualified && wait && known;
                // A settled specialization's member that comes from a base this prototype would have to instantiate.
                const bool type = n.qualified && !known && ((flags & NF_DECLARATION) != 0 || k == K_IDENT || k == K_SCOPE);
                n.kind = (flags & NF_TYPENAME) != 0 || type || (n.qualified && scope == 0 && k == K_SCOPE) || (n.qualified && open && k == K_SCOPE) ? N_TYPE : n.waits ? N_VALUE : N_NONE;
                n.type = n.kind == N_TYPE ? make_type(T_MEMBER_NAME, 0, outer != 0 ? outer : scope != 0 ? decls[scopes[scope].decl].type : 0, name, wait && known) : 0;
                if (n.kind == N_NONE)
                {
                    unfound += 1;
                }
            }
            // Template arguments: behind a template's name, or behind one that nothing declares (C++20).
            const bool takes = k == K_LT &&
                               (told || n.kind == N_TEMPLATE || (d != 0 && (decls[d].flags & F_TEMPLATE) != 0) || (d != 0 && decls[d].kind == D_FUNC && any_template(d)) ||
                                (n.kind == N_NONE && !n.qualified && block != 0) || (n.kind == N_TYPE && d == 0));
            if (takes)
            {
                bool wait = false;
                const u32 args = read_template_args(&wait);
                n.args = true;
                n.args_wait = wait;
                if (n.kind == N_TEMPLATE || (n.kind == N_TYPE && d != 0 && (decls[d].flags & F_TEMPLATE) != 0))
                {
                    // An injected class name stands for its template here.
                    const u32 templ = decls[d].kind == D_TYPEDEF && decls[d].inner != 0 ? decls[d].inner : d;
                    n.kind = N_TYPE;
                    n.type = spec_type(templ, args, block == 0 && ((flags & NF_HEAD) != 0 || ((flags & (NF_DECLARATION | NF_DECLARATOR)) != 0 && class_name == 0 && k == K_SCOPE)));
                }
                else if (n.kind == N_TYPE)
                {
                    n.type = make_type(T_SPEC, 1, n.type, args, waits(n.type) || wait);
                }
                else if (told && n.waits && k == K_SCOPE)
                {
                    n.kind = N_TYPE;
                    n.type = make_type(T_MEMBER_NAME, 1, outer, name, true);
                }
            }
            if (k == K_SCOPE && peek(1) != K_STAR && !((flags & NF_DECLARATOR) != 0 && n.kind == N_VALUE))
            {
                if (n.kind == N_NAMESPACE)
                {
                    scope = decls[d].inner;
                    outer = 0;
                }
                else if (n.kind == N_TYPE || n.waits)
                {
                    outer = n.kind == N_TYPE ? n.type : make_type(T_MEMBER_NAME, 0, outer, name, true);
                    scope = scope_of(outer, &known);
                    // A class inside a template can be specialized for some arguments: from outside, its members aren't known.
                    if (scope != 0 && types[bare(outer)].op == T_CLASS && waits(outer) && !encloses(types[bare(outer)].a) && !((flags & (NF_DECLARATION | NF_DECLARATOR | NF_HEAD)) != 0 && block == 0))
                    {
                        scope = 0;
                    }
                }
                else
                {
                    refuse("a qualifier that names no scope");
                }
                n.qualified = true;
                n.before = name;
                next();
                more = true;
            }
            else if ((flags & NF_DECLARATION) != 0 && n.kind == N_TYPE && k == K_LPAREN && types[n.type].op == T_CLASS &&
                     ((!n.qualified && types[n.type].a == class_name && class_name != 0 && !(peek(1) == K_STAR || peek(1) == K_AMP)) ||
                      (n.qualified && scope == decls[types[n.type].a].inner)))
            {
                n.kind = N_CONSTRUCTOR;
                n.name = NAME_CONSTRUCTOR;
            }
        }
        else if (k == K_OPERATOR)
        {
            u32 type = 0;
            bool open = false;
            next();
            n.name = read_operator_name(&type);
            n.kind = N_VALUE;
            n.type = type;
            if (!n.qualified)
            {
                n.decl = (flags & (NF_DECLARATION | NF_DECLARATOR)) != 0 ? 0 : lookup(n.name);
                n.member = n.decl != 0 && scopes[decls[n.decl].scope].kind == S_CLASS;
            }
            else if (scope != 0)
            {
                n.decl = scopes[scope].kind == S_CLASS ? find_member(scope, n.name, &open) : follow(find_qualified(scope, n.name));
            }
            n.waits = n.decl == 0 && ((outer != 0 && waits(outer)) || open);
            if (k == K_LT && (told || (n.decl != 0 && any_template(n.decl))) && (flags & (NF_DECLARATION | NF_DECLARATOR)) == 0)
            {
                read_template_args(&n.args_wait);
                n.args = true;
            }
        }
        else if (k == K_BITNOT)
        {
            next();
            if (k == K_DECLTYPE)
            {
                read_decltype();
            }
            else
            {
                next();
                if (k == K_LT)
                {
                    bool wait = false;
                    read_template_args(&wait);
                }
            }
            n.name = NAME_DESTRUCTOR;
            n.kind = N_VALUE;
            n.decl = 0;
            n.waits = outer != 0 && waits(outer);
        }
        else if (k == K_NEW || k == K_DELETE)
        {
            refuse("::new as a name");
        }
        else
        {
            refuse("a name expected");
        }
    }
    return n;
}

static u32 value_arg_type(u32 at, bool wait)
{
    return make_type(T_VALUE, 0, at, 0, wait);
}

// <...>: a list of the arguments' types, constants as T_VALUE rows.
static u32 read_template_args(bool* wait)
{
    const u32 outside = angle;
    u32 list = 0;
    next();
    angle = 1;
    while (k != K_GT && k != K_SHR && k != K_GE && k != K_SHR_ASSIGN)
    {
        u32 t = 0;
        const u32 at = p;
        Name n = { 0 };
        const bool named = k == K_IDENT || k == K_SCOPE;
        bool type = false;
        if (named)
        {
            n = read_name(0);
            // T(...) and T{...} are values unless ( opens a declarator or a parameter list.
            type = n.kind == N_TYPE && k != K_LBRACE && !(k == K_LPAREN && !opens_type_suffix());
        }
        else
        {
            type = starts_type() && !(peek(1) == K_LPAREN && k != K_DECLTYPE && k != K_TYPEOF && k != K_TRANSFORM && k != K_TYPENAME && !opens_type_suffix_at(1)) && peek(1) != K_LBRACE;
        }
        if (n.kind == N_TEMPLATE && (k == K_COMMA || k == K_GT || k == K_SHR || k == K_ELLIPSIS))
        {
            t = decls[n.decl].kind == D_TPARM_TEMPLATE ? make_type(T_TEMPLATE, 1, decls[n.decl].inner, 0, true) : make_type(T_TEMPLATE, 0, n.decl, 0, decls[n.decl].kind == D_TPARM_TEMPLATE || scopes[decls[n.decl].scope].waits != 0);
        }
        else if (type)
        {
            t = named ? read_type_after(n) : read_type_id();
        }
        else
        {
            const u8 first = k;
            INSIDE_BEGIN();
            const Ex e = named ? read_assignment_after(n) : read_assignment();
            INSIDE_END(at);
            const bool single = done == at;
            t = single && named && e.decl != 0 && decls[e.decl].kind == D_TPARM_VALUE ? make_type(T_VALUE, 2, decls[e.decl].inner, 0, true)
                : single && (first == K_TRUE || first == K_FALSE) ? make_type(T_VALUE, 1, first == K_TRUE, 0, false)
                : single && first == K_LIT_INT ? make_type(T_VALUE, 1, td[at], 0, false)
                : value_arg_type(at, e.waits || e.value);
        }
        const bool pack = k == K_ELLIPSIS;
        if (pack)
        {
            next();
        }
        list = list_of(list, t, pack);
        if (k == K_COMMA)
        {
            next();
        }
        else if (k != K_GT && k != K_SHR && k != K_GE && k != K_SHR_ASSIGN)
        {
            refuse("template arguments");
        }
    }
    close_angle();
    angle = outside;
    *wait = list != 0 && waits(list);
    return list;
}
