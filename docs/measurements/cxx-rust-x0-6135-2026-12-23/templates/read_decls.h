// buster#6135, X0.2: reading specifiers, declarators, classes and namespaces. Included by read.c.

enum
{
    SP_TYPEDEF = 1, SP_STATIC = 2, SP_FRIEND = 4, SP_EXTERN = 8, SP_CONST = 16, SP_AUTO = 32, SP_CONSTRUCTOR = 64, SP_NAMED = 128, SP_NO_TYPE = 256,
    SP_CONSTEXPR = 512,
};

typedef struct Specs Specs;
struct Specs
{
    u32 type;
    u32 flags;
    Name name; // a constructor's, destructor's or operator's name that came with the specifiers
};

enum { DC_ABSTRACT = 1, DC_MAYBE = 2, DC_BLOCK = 4, DC_NEW = 8, DC_FUNCTION = 16 };

typedef struct Dcl Dcl;
struct Dcl
{
    u32 type;
    Name name;
    u32 parm;
    u16 parms;
    bool named;
    bool function;
    bool pack;
    bool abbreviated; // a parameter is auto: a template without a header
};

static Dcl read_declarator(u32 base, u32 flags, const Name* given);
static u32 header_list(void);
static void read_declaration(void);
static void read_class_body(u32 d, u32 parent);

static inline u32 home_of(u32 s)
{
    while (scopes[s].kind == S_TPARMS)
    {
        s = scopes[s].parent;
    }
    return s;
}

// In a body a name lasts to the block's end, unless it is a local class's member.
static void declare(u32 id)
{
    if (block != 0 && class_name == 0)
    {
        bind_local(id);
    }
    else
    {
        enter(id);
    }
}

// A class's member, in order. An instance needs only its type beside the pattern's row.
static inline void keep_member(u32 id)
{
    if (class_name != 0 && block == 0 && (METHOD == METHOD_TAPE || rereading))
    {
        member_types[member_count] = decls[id].type;
        member_count += 1;
    }
}

static inline bool in_waiting_scope(void)
{
    return scopes[here].waits != 0;
}

static u32 find_qualified(u32 scope, u32 name)
{
    u32 d = seen(find_in(scope, name));
    for (u32 l = scopes[scope].links; d == 0 && l != 0; l = links[l].next)
    {
        d = links[l].scope != 0 && links[l].scope != scope ? find_qualified(links[l].scope, name) : 0;
    }
    return d;
}

// ---------------------------------------------------------------------------
// Is it a type?
// ---------------------------------------------------------------------------

static inline bool type_word(u8 kind)
{
    return (kind >= K_VOID && kind <= K_FLOAT16) || kind == K_CONST || kind == K_VOLATILE || kind == K_AUTO || kind == K_TYPENAME ||
           (kind >= K_CLASS && kind <= K_ENUM) || kind == K_TYPEOF || kind == K_TRANSFORM || kind == K_COMPLEX;
}

// Whether a type starts at the current token. Reads a longer name and goes back.
static bool starts_type(void)
{
    bool result = type_word(k);
    if (!result && (k == K_IDENT || k == K_SCOPE || k == K_DECLTYPE))
    {
        const u8 after = peek(1);
        if (k == K_IDENT && after != K_SCOPE && after != K_LT)
        {
            const u32 d = lookup(td[p]);
            const u8 kind = decls[d].kind;
            result = d != 0 && (kind == D_CLASS || kind == D_ENUM || kind == D_TYPEDEF || kind == D_TPARM_TYPE || (kind == D_USING_WAITS && (decls[d].flags & F_USING_TYPE) != 0) ||
                                (kind == D_CONCEPT && after == K_AUTO) || kind == D_TPARM_TEMPLATE);
        }
        else
        {
            const u32 at = p;
            const u32 was = done;
            const bool mute = muted;
            muted = true;
            const Name n = read_name(0);
            muted = mute;
            result = n.kind == N_TYPE || n.kind == N_TEMPLATE || (n.kind == N_VALUE && n.decl != 0 && decls[n.decl].kind == D_CONCEPT && k == K_AUTO);
            jump(at);
            done = was;
        }
    }
    return result;
}

static bool starts_type_at(u32 at)
{
    const u32 was = p;
    const u32 used = done;
    const u8 kind = k;
    jump(at);
    const bool result = starts_type();
    p = was;
    k = kind;
    done = used;
    return result;
}

// Behind a type, at (: does it open a declarator without a name or a parameter list, and not a value's arguments?
static bool opens_type_suffix_at(u32 n)
{
    const u8 after = peek(n + 1u);
    return after == K_STAR || after == K_AMP || after == K_LAND || after == K_RPAREN || after == K_ELLIPSIS || starts_type_at(p + n + 1u);
}

static bool opens_type_suffix(void)
{
    return opens_type_suffix_at(0);
}

static u32 read_decltype(void)
{
    u32 t;
    next();
    if (peek(1) == K_AUTO && peek(2) == K_RPAREN)
    {
        skip_pair();
        t = make_type(T_AUTO, 0, 0, 0, block != 0 && in_waiting_scope());
    }
    else
    {
        const u32 outside = angle;
        const u32 at = p;
        angle = 0;
        next();
        INSIDE_BEGIN();
        const Ex e = read_expression();
        want(K_RPAREN);
        INSIDE_END(at - 1u);
        angle = outside;
        t = e.waits ? make_type(T_DECLTYPE, 0, at, 0, true) : e.type != 0 && !waits(e.type) ? e.type : make_type(T_DECLTYPE, 0, at, 0, false);
    }
    return t;
}

static Specs read_specs(u32 flags, const Name* given)
{
    Specs s = { 0 };
    u32 base = 0;
    u32 longs = 0;
    bool is_unsigned = false;
    bool is_signed = false;
    bool is_short = false;
    bool words = false;
    bool more = true;
    bool qualified = false;
    if (given != NULL)
    {
        s.type = given->type;
        s.flags |= given->kind == N_TEMPLATE ? SP_AUTO : 0u;
    }
    while (more)
    {
        switch (k)
        {
            case K_VOID: case K_BOOL: case K_CHAR8: case K_CHAR16: case K_CHAR32: case K_WCHAR: case K_FLOAT: case K_FLOAT128: case K_FLOAT16:
            case K_CHAR: case K_INT: case K_DOUBLE: case K_INT128:
            {
                static const u8 which[] = { B_VOID, B_BOOL, B_CHAR, B_CHAR8, B_CHAR16, B_CHAR32, B_WCHAR, 0, B_INT, 0, 0, 0, B_FLOAT, B_DOUBLE, B_INT128, B_FLOAT128, B_FLOAT16 };
                base = which[k - K_VOID];
                words = true;
                next();
                break;
            }
            case K_SHORT: is_short = true; words = true; next(); break;
            case K_LONG: longs += 1; words = true; next(); break;
            case K_SIGNED: is_signed = true; words = true; next(); break;
            case K_UNSIGNED: is_unsigned = true; words = true; next(); break;
            case K_COMPLEX: words = true; next(); break;
            case K_CONST: case K_VOLATILE: qualified = true; s.flags |= k == K_CONST ? SP_CONST : 0; next(); break;
            case K_RESTRICT: next(); break;
            case K_TYPEDEF: s.flags |= SP_TYPEDEF; next(); break;
            case K_STATIC: s.flags |= SP_STATIC; next(); break;
            case K_EXTERN: s.flags |= SP_EXTERN; next(); break;
            case K_FRIEND: s.flags |= SP_FRIEND; next(); break;
            case K_CONSTEXPR: case K_CONSTEVAL: s.flags |= SP_CONST | SP_CONSTEXPR; next(); break;
            case K_CONSTINIT: case K_INLINE: case K_VIRTUAL: case K_MUTABLE: case K_THREAD_LOCAL: case K_REGISTER: case K_EXTENSION: next(); break;
            case K_EXPLICIT:
                next();
                if (k == K_LPAREN)
                {
                    skip_pair();
                }
                break;
            case K_ATTRIBUTE: case K_ALIGNAS: skip_attributes(); break;
            case K_LBRACKET:
                more = peek(1) == K_LBRACKET;
                if (more)
                {
                    skip_attributes();
                }
                break;
            case K_AUTO: s.flags |= SP_AUTO; next(); break;
            case K_TYPEOF:
            {
                const u32 at = p;
                next();
                next();
                bool wait;
                if (starts_type())
                {
                    const u32 t = read_type_id();
                    s.type = t;
                    wait = waits(t);
                }
                else
                {
                    const Ex e = read_expression();
                    wait = e.waits;
                    s.type = e.type;
                }
                want(K_RPAREN);
                s.type = s.type != 0 ? s.type : make_type(T_DECLTYPE, 0, at, 0, wait);
                break;
            }
            case K_TRANSFORM:
            {
                const u32 at = p;
                next();
                next();
                const u32 t = read_type_id();
                want(K_RPAREN);
                s.type = make_type(T_DECLTYPE, 1, waits(t) ? t : at, 0, waits(t));
                break;
            }
            case K_TYPENAME:
            {
                if (s.type != 0 || words)
                {
                    more = false;
                }
                else
                {
                    next();
                    const Name n = read_name(NF_TYPENAME);
                    s.type = n.type;
                    if (n.kind == N_TEMPLATE)
                    {
                        s.flags |= SP_AUTO;
                    }
                }
                break;
            }
            case K_CLASS: case K_STRUCT: case K_UNION: s.type = read_class(s.flags); break;
            case K_ENUM: s.type = read_enum(); break;
            case K_IDENT: case K_SCOPE: case K_DECLTYPE:
                if (s.type != 0 || words || (s.flags & SP_AUTO) != 0)
                {
                    more = false;
                }
                else if (k == K_DECLTYPE && !(td[p + 1u] + 1u < tn && tk[td[p + 1u] + 1u] == K_SCOPE))
                {
                    const bool deduced = peek(2) == K_AUTO && peek(3) == K_RPAREN;
                    s.type = read_decltype();
                    s.flags |= deduced ? SP_AUTO : 0u;
                    s.type = deduced ? 0u : s.type;
                }
                else
                {
                    const Name n = read_name(NF_DECLARATION);
                    if (n.kind == N_TYPE)
                    {
                        s.type = n.type;
                    }
                    else if (n.kind == N_CONSTRUCTOR || (n.kind == N_TEMPLATE && k == K_LPAREN && block == 0))
                    {
                        s.flags |= SP_CONSTRUCTOR | SP_NAMED | SP_NO_TYPE;
                        s.name = n;
                        s.name.kind = N_CONSTRUCTOR;
                        s.name.name = NAME_CONSTRUCTOR;
                        more = false;
                    }
                    else if (n.kind == N_TEMPLATE)
                    {
                        s.flags |= SP_AUTO; // its arguments are deduced
                        s.type = n.type;
                    }
                    else if (n.kind == N_VALUE && n.decl != 0 && decls[n.decl].kind == D_CONCEPT)
                    {
                        // A constraint on the auto that follows.
                    }
                    else if (n.kind == N_VALUE && (n.name == NAME_DESTRUCTOR || n.name == NAME_CONVERSION))
                    {
                        s.flags |= SP_NAMED | SP_NO_TYPE;
                        s.name = n;
                        more = false;
                    }
                    else if (n.kind == N_NONE && !n.qualified && (k == K_IDENT || k == K_STAR || k == K_AMP))
                    {
                        // From a base that this prototype would have to instantiate.
                        s.type = make_type(T_MEMBER_NAME, 0, 0, n.name, false);
                    }
                    else
                    {
                        refuse(n.kind == N_NONE ? "a type that nothing declares" : "a value where a type belongs");
                    }
                }
                break;
            default: more = false; break;
        }
    }
    if (words)
    {
        const bool integer = base == 0 || base == B_INT;
        s.type = base == B_CHAR ? is_unsigned ? B_UCHAR : is_signed ? B_SCHAR : B_CHAR
                 : base == B_INT128 ? is_unsigned ? B_UINT128 : B_INT128
                 : base == B_DOUBLE ? longs != 0 ? B_LDOUBLE : B_DOUBLE
                 : !integer ? base
                 : is_short ? is_unsigned ? B_USHORT : B_SHORT
                 : longs == 1 ? is_unsigned ? B_ULONG : B_LONG
                 : longs == 2 ? is_unsigned ? B_ULLONG : B_LLONG
                 : is_unsigned ? B_UINT : B_INT;
    }
    if ((s.flags & SP_AUTO) != 0 && s.type == 0)
    {
        s.type = make_type(T_AUTO, 1, 0, 0, false);
    }
    s.type = qualified && s.type != 0 ? cv(s.type) : s.type;
    if (s.type == 0)
    {
        s.flags |= SP_NO_TYPE;
    }
    (void)flags;
    return s;
}

static u32 read_abstract(u32 t)
{
    // Most types end here.
    return LIKELY(k != K_STAR && k != K_AMP && k != K_LAND && k != K_LPAREN && k != K_LBRACKET && k != K_CONST && k != K_IDENT && k != K_SCOPE) ? t
                                                                                                                              : read_declarator(t, DC_ABSTRACT, NULL).type;
}

static u32 read_type_after(Name n)
{
    u32 t = n.type;
    if (n.kind == N_VALUE && k == K_AUTO)
    {
        next();
        t = make_type(T_AUTO, 1, 0, 0, false);
    }
    while (k == K_CONST || k == K_VOLATILE)
    {
        next();
        t = cv(t);
    }
    return read_abstract(t);
}

static u32 read_type_id(void)
{
    const Specs s = read_specs(0, NULL);
    if (s.type == 0)
    {
        refuse("a type expected");
    }
    return read_abstract(s.type);
}

// The type of `operator T`: pointers and references, but no parameters.
static u32 read_conversion_type(void)
{
    u32 t = read_specs(0, NULL).type;
    while (k == K_STAR || k == K_AMP || k == K_LAND || k == K_CONST || k == K_VOLATILE)
    {
        t = k == K_STAR ? pointer_to(t) : k == K_CONST || k == K_VOLATILE ? cv(t) : make_type(k == K_AMP ? T_LREF : T_RREF, 0, t, 0, waits(t));
        next();
    }
    return t;
}

// ---------------------------------------------------------------------------
// Declarators
// ---------------------------------------------------------------------------

// (...): the parameters' types as a list. DECLARE keeps a row for each, whose names stay bound until the declarator ends.
static u32 read_params(bool declare, Dcl* d)
{
    const u32 outside = angle;
    u32 list = 0;
    angle = 0;
    next();
    d->parm = decl_count;
    d->parms = 0;
    while (k != K_RPAREN)
    {
        if (k == K_ELLIPSIS)
        {
            next();
        }
        else
        {
            skip_attributes();
            if (k == K_THIS)
            {
                next();
            }
            const Specs s = read_specs(0, NULL);
            const Dcl e = read_declarator(s.type, DC_MAYBE, NULL);
            u32 t = e.type;
            if ((s.flags & SP_AUTO) != 0)
            {
                // A template parameter without a header.
                d->abbreviated = true;
                t = make_type(T_TPARM, 1, 0xff0000u | d->parms, 0, true);
            }
            if (!(t == B_VOID && k == K_RPAREN && !e.named))
            {
                list = list_of(list, t, e.pack);
            }
            if (declare || (rereading && e.named))
            {
                const u32 id = add_decl(0, e.named ? e.name.name : name_count, D_PARAM, (u8)((waits(t) ? F_WAITS : 0) | (e.pack ? F_PACK : 0)), e.named ? e.name.pos : p, t);
                d->parms += 1;
                if (e.named)
                {
                    bind_local(id);
                }
            }
            if (k == K_ASSIGN)
            {
                next();
                read_initializer_value();
            }
        }
        if (k == K_COMMA)
        {
            next();
        }
        else if (k != K_RPAREN && k != K_ELLIPSIS)
        {
            refuse("a parameter");
        }
    }
    next();
    angle = outside;
    return list;
}

static void read_constraint(void)
{
    bool more = true;
    while (more)
    {
        if (k == K_LPAREN)
        {
            const u32 outside = angle;
            angle = 0;
            next();
            read_expression();
            want(K_RPAREN);
            angle = outside;
        }
        else
        {
            read_primary_only();
        }
        more = k == K_LAND || k == K_LOR;
        if (more)
        {
            next();
        }
    }
}

// Behind a parameter list: qualifiers, the exception specification, attributes, a trailing type and a constraint.
static u32 read_function_tail(u32 result)
{
    bool more = true;
    while (more)
    {
        switch (k)
        {
            case K_CONST: case K_VOLATILE: case K_AMP: case K_LAND: case K_RESTRICT: next(); break;
            case K_NOEXCEPT: case K_THROW:
                next();
                if (k == K_LPAREN)
                {
                    skip_pair(); // a complete-class context: read when asked for
                }
                break;
            case K_ATTRIBUTE: case K_ASM: skip_attributes(); break;
            case K_LBRACKET:
                more = peek(1) == K_LBRACKET;
                if (more)
                {
                    skip_attributes();
                }
                break;
            case K_ARROW: next(); result = read_type_id(); break;
            case K_REQUIRES: next(); read_constraint(); break;
            default: more = false; break;
        }
    }
    return result;
}

static bool member_pointer_follows(void)
{
    bool result = false;
    if ((k == K_IDENT && (peek(1) == K_SCOPE || peek(1) == K_LT)) || k == K_SCOPE)
    {
        const u32 at = p;
        const u32 was = done;
        const bool mute = muted;
        muted = true;
        const Name n = read_name(0);
        muted = mute;
        result = n.kind == N_TYPE && k == K_SCOPE && peek(1) == K_STAR;
        jump(at);
        done = was;
    }
    return result;
}

static Dcl read_declarator(u32 base, u32 flags, const Name* given)
{
    Dcl d = { .type = base };
    bool more = true;
    while (more)
    {
        switch (k)
        {
            case K_STAR: next(); d.type = pointer_to(d.type); break;
            case K_AMP: next(); d.type = d.type == 0 ? 0 : make_type(T_LREF, 0, d.type, 0, waits(d.type)); break;
            case K_LAND: next(); d.type = d.type == 0 ? 0 : make_type(T_RREF, 0, d.type, 0, waits(d.type)); break;
            case K_CONST: case K_VOLATILE: next(); d.type = cv(d.type); break;
            case K_RESTRICT: next(); break;
            case K_ATTRIBUTE: skip_attributes(); break;
            case K_ELLIPSIS:
                // In an abstract declarator the expansion belongs to the caller's list.
                more = (flags & DC_ABSTRACT) == 0 && (flags & DC_MAYBE) != 0;
                if (more)
                {
                    next();
                    d.pack = true;
                }
                break;
            case K_IDENT: case K_SCOPE:
                more = given == NULL && member_pointer_follows();
                if (more)
                {
                    const Name n = read_name(0);
                    next();
                    next();
                    d.type = make_type(T_MEMBER_POINTER, 0, n.type, d.type, waits(n.type) || waits(d.type));
                }
                break;
            default: more = false; break;
        }
    }
    u32 inner = 0;
    if (given != NULL)
    {
        d.name = *given;
        d.named = true;
    }
    else if (k == K_LPAREN && (flags & DC_NEW) == 0 &&
             (peek(1) == K_STAR || peek(1) == K_AMP || peek(1) == K_LAND || (peek(1) == K_LPAREN && (flags & DC_ABSTRACT) == 0 && !starts_type_at(p + 2u)) ||
              ((peek(1) == K_IDENT || peek(1) == K_SCOPE) && (((flags & DC_ABSTRACT) == 0 && !starts_type_at(p + 1u)) || member_pointer_at(p + 1u)))))
    {
        inner = p + 1u;
        skip_pair();
    }
    else if ((flags & (DC_ABSTRACT | DC_NEW)) == 0 && k == K_IDENT && peek(1) != K_SCOPE && peek(1) != K_LT)
    {
        d.name = (Name){ .kind = N_VALUE, .name = td[p], .begin = p, .pos = p };
        d.named = true;
        next();
    }
    else if ((flags & (DC_ABSTRACT | DC_NEW)) == 0 && (k == K_IDENT || k == K_SCOPE || k == K_OPERATOR || k == K_BITNOT))
    {
        d.name = read_name(NF_DECLARATOR);
        d.named = true;
    }
    const u32 outer_here = here;
    if (d.named && d.name.qualified && d.name.scope != 0)
    {
        here = d.name.scope; // the parameters' names are looked up in the member's class
    }
    more = true;
    while (more)
    {
        if (k == K_LPAREN && (flags & DC_NEW) == 0 && !d.function &&
            (!d.named || (flags & DC_FUNCTION) != 0 || peek(1) == K_RPAREN || peek(1) == K_ELLIPSIS || starts_type_at(p + 1u) || peek(1) == K_LBRACKET))
        {
            const u32 list = read_params(d.named && (flags & DC_MAYBE) == 0 && !(rereading && block == 0), &d);
            const u32 result = read_function_tail(d.type);
            d.type = make_type(T_FUNC, 0, result, list, (result != 0 && waits(result)) || (list != 0 && waits(list)));
            d.function = true;
        }
        else if (k == K_LBRACKET && peek(1) != K_LBRACKET)
        {
            const u32 outside = angle;
            const u32 at = p;
            bool wait = false;
            angle = 0;
            next();
            if (k != K_RBRACKET)
            {
                INSIDE_BEGIN();
                const Ex e = read_expression();
                INSIDE_END(at + 1u);
                wait = e.waits || e.value;
            }
            want(K_RBRACKET);
            angle = outside;
            d.type = make_type(T_ARRAY, 0, d.type, at, wait || waits(d.type));
        }
        else if (k == K_ATTRIBUTE || k == K_ASM || (k == K_LBRACKET && peek(1) == K_LBRACKET))
        {
            skip_attributes();
        }
        else
        {
            more = false;
        }
    }
    if (inner != 0)
    {
        // The parentheses' declarator applies to the type that everything around them makes.
        const u32 end = p;
        const u8 kind = k;
        const u32 used = done;
        jump(inner);
        const u32 parm = d.parm;
        const u16 parms = d.parms;
        d = read_declarator(d.type, flags, NULL);
        if (k != K_RPAREN)
        {
            refuse("a declarator in parentheses");
        }
        if (!d.function)
        {
            d.parm = parm;
            d.parms = parms;
        }
        p = end;
        k = kind;
        done = used;
    }
    here = outer_here;
    return d;
}

static bool member_pointer_at(u32 at)
{
    const u32 was = p;
    const u32 used = done;
    const u8 kind = k;
    jump(at);
    const bool result = member_pointer_follows();
    p = was;
    k = kind;
    done = used;
    return result;
}

// ---------------------------------------------------------------------------
// Classes and enumerations
// ---------------------------------------------------------------------------

static bool is_final(void)
{
    return k == K_IDENT && td[p] == word_final;
}

static u32 declare_class(u32 scope, u32 name, u32 pos, bool templ)
{
    const bool wait = in_waiting_scope() || (block != 0 && body_waits);
    const u32 d = add_decl(scope, name, D_CLASS, (u8)((templ ? F_TEMPLATE : 0) | (wait ? F_WAITS : 0)), pos, 0);
    decls[d].type = make_type(T_CLASS, 0, d, 0, wait);
    own_list[d] = templ && scopes[here].kind == S_TPARMS ? header_list() : 0;
    return d;
}

// The parameters of the header around the current place, as the arguments that name the template itself.
static u32 header_list(void)
{
    u32 list = 0;
    for (u32 i = scopes[here].first; i < scopes[here].last; i += 1)
    {
        const Decl* const d = &decls[i];
        if (d->scope == here && d->kind >= D_TPARM_TYPE && d->kind <= D_TPARM_TEMPLATE)
        {
            const u32 t = d->kind == D_TPARM_TYPE ? d->type : d->kind == D_TPARM_VALUE ? make_type(T_VALUE, 2, d->inner, 0, true) : make_type(T_TEMPLATE, 1, d->inner, 0, true);
            list = list_of(list, t, (d->flags & F_PACK) != 0);
        }
    }
    return list;
}

static bool head_ends(void)
{
    return k == K_LBRACE || k == K_COLON || k == K_SEMI || is_final();
}

static u32 read_class(u32 flags)
{
    u32 d = 0;
    u32 type = 0;
    u32 outside = 0; // the class that a qualified head names
    const u32 home = home_of(here);
    const bool templ = scopes[here].kind == S_TPARMS;
    next();
    skip_attributes();
    if (k == K_IDENT)
    {
        const u32 at = p;
        const u32 name = td[p];
        const u8 after = peek(1);
        const bool simple = after != K_LT && after != K_SCOPE;
        if (simple)
        {
            next();
            if (head_ends() && !(k == K_SEMI && (flags & SP_FRIEND) != 0))
            {
                const u32 have = find_in(home, name);
                d = have;
                while (d != 0 && decls[d].kind != D_CLASS)
                {
                    d = decls[d].prev;
                }
                if (d == 0)
                {
                    d = declare_class(home, name, at, templ);
                    declare(d);
                }
                else if (block != 0 && class_name == 0)
                {
                    d = declare_class(home, name, at, templ);
                    bind_local(d);
                }
                else if (templ && !rereading)
                {
                    // A friend declaration may have come first, with its parameters at another depth.
                    own_list[d] = header_list();
                }
            }
            else
            {
                // An elaborated type: found, or declared in the namespace around.
                d = lookup(name);
                if (d == 0 || decls[d].kind != D_CLASS)
                {
                    if (d != 0 && decls[d].kind == D_TYPEDEF)
                    {
                        type = decls[d].type;
                    }
                    else
                    {
                        u32 s = home;
                        while (scopes[s].kind == S_CLASS || scopes[s].kind == S_TPARMS)
                        {
                            s = scopes[s].parent;
                        }
                        d = add_decl(s, name, D_CLASS, templ ? F_TEMPLATE : 0, at, 0);
                        decls[d].type = make_type(T_CLASS, 0, d, 0, templ);
                        own_list[d] = templ ? header_list() : 0;
                        enter(d);
                    }
                }
                type = type != 0 ? type : decls[d].type;
                d = 0;
            }
        }
        else
        {
            const Name n = read_name(NF_TYPENAME | NF_HEAD);
            if (head_ends() && (flags & SP_FRIEND) == 0)
            {
                const u32 named = types[n.type].op == T_CLASS ? types[n.type].a : 0;
                if (named != 0 && templ && n.args && !n.qualified && k != K_SEMI && (own_list[named] != 0 || (decls[named].inner != 0 && decls[named].count != 0)))
                {
                    // A specialization that only its constraint sets apart.
                    const u32 of = own_list[named] != 0 ? named : decls[named].prev;
                    d = declare_class(decls[of].scope, decls[of].name, n.pos, false);
                    decls[d].count = 1;
                    decls[d].prev = of;
                }
                else if (types[n.type].op == T_CLASS)
                {
                    d = types[n.type].a;
                    outside = n.qualified ? n.scope : 0;
                }
                else if (types[n.type].op == T_SPEC && decls[types[n.type].a].kind == D_CLASS)
                {
                    // A partial or explicit specialization.
                    const u32 of = types[n.type].a;
                    const u32 args = types[n.type].b;
                    d = declare_class(decls[of].scope, decls[of].name, n.pos, false);
                    decls[d].count = 1;
                    decls[d].prev = of; // the template that its injected name stands for
                    specs[spec_count] = (Spec){ .args = args, .decl = d, .next = decls[of].body };
                    decls[of].body = spec_count;
                    spec_count += 1;
                }
                else
                {
                    refuse("a class's head");
                }
            }
            else
            {
                type = n.type;
            }
        }
    }
    else if (k == K_SCOPE)
    {
        const Name n = read_name(NF_TYPENAME | NF_HEAD);
        type = n.type;
        d = head_ends() && types[n.type].op == T_CLASS ? types[n.type].a : 0;
        outside = n.scope;
    }
    else if (rereading)
    {
        // The pattern's own unnamed class: the classes are in the tape's order.
        u32 low = 0;
        u32 high = class_body_count;
        while (high - low > 1u)
        {
            const u32 middle = (low + high) / 2u;
            low = class_bodies[middle].head <= p ? middle : low;
            high = class_bodies[middle].head <= p ? high : middle;
        }
        d = class_bodies[low].decl;
    }
    else
    {
        d = declare_class(home, name_count, p, false);
    }
    if (d != 0)
    {
        type = decls[d].type;
        if (is_final())
        {
            next();
        }
        if (rereading && (k == K_LBRACE || k == K_COLON))
        {
            // A member class is instantiated on its own, when something needs it.
            while (k != K_LBRACE)
            {
                next();
            }
            skipped_tokens += td[p] + 1u - p;
            skip_pair();
            skip_attributes();
        }
        else if (k == K_LBRACE || k == K_COLON)
        {
            u32 parent = here;
            if (outside != 0)
            {
                // The names around it are those of the class or namespace that qualifies it, behind its own header's.
                parent = templ ? here : outside;
                scopes[here].parent = templ ? outside : scopes[here].parent;
                scopes[here].chain = templ ? 0 : scopes[here].chain;
            }
            read_class_body(d, parent);
            skip_attributes();
        }
    }
    return type;
}

static void read_class_body(u32 d, u32 parent)
{
    const u32 outer_here = here;
    const u32 head = p;
    const u32 name = decls[d].name;
    const bool wait = waits(decls[d].type);
    // Read again for new arguments, a class's names are those of its pattern.
    const bool again = rereading && decls[d].inner != 0;
    const u32 s = again ? decls[d].inner : add_scope(parent, d, S_CLASS, wait);
    const u32 templ = decls[d].count != 0 ? decls[d].prev : (decls[d].flags & F_TEMPLATE) != 0 ? d : 0;
    const u32 inject = add_decl(s, name, D_TYPEDEF, (u8)((templ != 0 ? F_TEMPLATE : 0) | (wait ? F_WAITS : 0)), decls[d].pos, decls[d].type);
    decls[inject].inner = templ;
    decls[d].inner = s;
    enter(inject);
    if (k == K_COLON)
    {
        do
        {
            next();
            skip_attributes();
            while (k == K_VIRTUAL || k == K_PUBLIC || k == K_PRIVATE || k == K_PROTECTED)
            {
                next();
            }
            skip_attributes();
            if (k == K_TYPENAME)
            {
                next();
            }
            const Name n = read_name(NF_TYPENAME);
            if (k == K_ELLIPSIS)
            {
                next();
            }
            bool known = true;
            // A base that is another class inside the template can be specialized for some arguments, like any that waits.
            const bool other = n.type != 0 && types[bare(n.type)].op == T_CLASS && waits(n.type) && !encloses(types[bare(n.type)].a);
            const u32 base = n.type != 0 && !other ? scope_of(n.type, &known) : 0;
            if (!again)
            {
                add_link(s, n.type, base);
            }
            scopes[s].waiting_base |= n.type == 0 || (waits(n.type) && base == 0) || (base != 0 && scopes[base].waiting_base);
        } while (k == K_COMMA);
    }
    if (k != K_LBRACE)
    {
        refuse("a class's members");
    }
    class_bodies[class_body_count++] = (ClassBody){ .decl = d, .head = head, .begin = p, .end = td[p], .scope = s, .parent = parent, .waits = wait };
    const u32 end = td[p];
    const u32 own = class_body_count - 1u;
    const u32 inside_before = body_tokens + skipped_tokens;
    const u32 outer_first = member_first;
    const u32 outer_kept = member_count;
    const u32 outer_class = class_name;
    const u32 outer_block = block;
    const u32 outer_angle = angle;
    const u32 first = body_count;
    angle = 0;
    next();
    here = s;
    class_name = d;
    while (p < end)
    {
        const u32 rows = decl_count;
        read_member(end);
        decl_count = rereading ? rows : decl_count;
    }
    done = end;
    jump(end + 1u);
    if (METHOD == METHOD_TAPE && !rereading && block == 0)
    {
        close_members(own, outer_kept);
    }
    (void)outer_first;
    class_bodies[own].inside = body_tokens + skipped_tokens - inside_before;
    here = outer_here;
    class_name = outer_class;
    angle = outer_angle;
    if (outer_block != 0)
    {
        read_local_bodies(first);
    }
}

static u32 read_enum(void)
{
    next();
    const bool scoped = k == K_CLASS || k == K_STRUCT;
    if (scoped)
    {
        next();
    }
    skip_attributes();
    const u32 home = home_of(here);
    const bool wait = in_waiting_scope() || (block != 0 && body_waits);
    u32 d = 0;
    u32 type = 0;
    if (k == K_IDENT && (peek(1) == K_LBRACE || peek(1) == K_COLON || peek(1) == K_SEMI))
    {
        d = find_in(home, td[p]);
        if (d == 0 || decls[d].kind != D_ENUM || block != 0)
        {
            d = add_decl(home, td[p], D_ENUM, wait ? F_WAITS : 0, p, 0);
            decls[d].type = make_type(T_ENUM_TYPE, 0, d, 0, wait);
            declare(d);
        }
        next();
    }
    else if (k == K_IDENT || k == K_SCOPE)
    {
        const Name n = read_name(NF_TYPENAME);
        type = n.type;
        d = types[type].op == T_ENUM_TYPE && (k == K_LBRACE || k == K_COLON) ? types[type].a : 0;
    }
    else
    {
        d = add_decl(home, name_count, D_ENUM, wait ? F_WAITS : 0, p, 0);
        decls[d].type = make_type(T_ENUM_TYPE, 0, d, 0, wait);
    }
    if (d != 0)
    {
        type = decls[d].type;
        if (k == K_COLON)
        {
            next();
            read_type_id();
        }
        if (k == K_LBRACE)
        {
            const u32 s = decls[d].inner != 0 ? decls[d].inner : add_scope(home, d, S_ENUM, wait);
            const u32 end = td[p];
            const u32 outside = angle;
            const u32 outer = here;
            decls[d].inner = s;
            scopes[s].parent = here;
            here = s;
            angle = 0;
            next();
            while (p < end)
            {
                const u32 name = td[p];
                const u32 at = p;
                bool value = false;
                if (k != K_IDENT)
                {
                    refuse("an enumerator");
                }
                next();
                skip_attributes();
                if (k == K_ASSIGN)
                {
                    next();
                    const Ex e = read_assignment();
                    value = e.waits || e.value;
                }
                const u8 flag = (u8)((wait ? F_WAITS : 0) | (value ? F_VALUE : 0));
                enter(add_decl(s, name, D_ENUMERATOR, flag, at, type));
                if (!scoped)
                {
                    const u32 again = add_decl(home, name, D_ENUMERATOR, flag, at, type);
                    declare(again);
                }
                if (k == K_COMMA)
                {
                    next();
                }
            }
            here = outer;
            angle = outside;
            done = end;
            jump(end + 1u);
            skip_attributes();
        }
    }
    return type;
}

// ---------------------------------------------------------------------------
// Templates' headers
// ---------------------------------------------------------------------------

static void skip_angles(void)
{
    u32 depth = 0;
    do
    {
        depth += k == K_LT;
        depth -= k == K_GT ? 1u : k == K_SHR ? 2u : 0u;
        next();
    } while (depth != 0);
}

// template <...>, leaving HERE at the parameters' scope, their names bound.
static void read_template_header(void)
{
    next();
    if (k != K_LT)
    {
        refuse("template");
    }
    next();
    const u32 s = add_scope(here, 0, S_TPARMS, true);
    const u32 depth = scopes[here].depth + 1u;
    const u32 outside = angle;
    u32 index = 0;
    scopes[s].depth = (u8)depth;
    scopes[s].first = decl_count;
    here = s;
    angle = 1;
    while (k != K_GT)
    {
        u8 kind = D_TPARM_VALUE;
        u32 type = 0;
        u32 name = name_count;
        u32 at = p;
        bool pack = false;
        Name n = { 0 };
        const u8 after = peek(1);
        const bool plain = (k == K_TYPENAME || k == K_CLASS) &&
                           (after == K_COMMA || after == K_GT || after == K_ASSIGN || after == K_ELLIPSIS || after == K_SHR ||
                            (after == K_IDENT && (peek(2) == K_COMMA || peek(2) == K_GT || peek(2) == K_ASSIGN || peek(2) == K_SHR)));
        if (k == K_TEMPLATE)
        {
            next();
            skip_angles();
            next(); // class or typename
            kind = D_TPARM_TEMPLATE;
        }
        else if (plain)
        {
            next();
            kind = D_TPARM_TYPE;
        }
        else if (k == K_IDENT || k == K_SCOPE)
        {
            n = read_name(0);
            kind = n.kind == N_VALUE && n.decl != 0 && decls[n.decl].kind == D_CONCEPT && k != K_AUTO ? D_TPARM_TYPE : D_TPARM_VALUE;
        }
        if (kind == D_TPARM_VALUE)
        {
            const Specs sp = read_specs(0, n.kind == N_TYPE ? &n : NULL);
            const Dcl d = read_declarator(sp.type, DC_MAYBE, NULL);
            type = d.type;
            pack = d.pack;
            name = d.named ? d.name.name : name;
            at = d.named ? d.name.pos : at;
            if ((sp.flags & SP_AUTO) != 0)
            {
                type = make_type(T_AUTO, 2, 0, 0, true);
            }
        }
        else
        {
            if (k == K_ELLIPSIS)
            {
                next();
                pack = true;
            }
            if (k == K_IDENT)
            {
                name = td[p];
                at = p;
                next();
            }
            type = make_type(T_TPARM, pack, (depth << 16) | index, 0, true);
        }
        const u32 id = add_decl(s, name, kind, (u8)((waits(type) ? F_WAITS : 0) | F_VALUE | (pack ? F_PACK : 0) | (kind == D_TPARM_TEMPLATE ? F_TEMPLATE : 0)), at, type);
        decls[id].inner = (depth << 16) | index;
        if (name != name_count)
        {
            enter(id);
            bind_local(id);
        }
        index += 1;
        if (k == K_ASSIGN)
        {
            next();
            if (kind == D_TPARM_TYPE)
            {
                read_type_id();
            }
            else if (kind == D_TPARM_TEMPLATE)
            {
                read_name(NF_TYPENAME);
            }
            else
            {
                read_assignment();
            }
        }
        if (k == K_COMMA)
        {
            next();
        }
        else if (k == K_SHR || k == K_GE)
        {
            refuse("a template header");
        }
        else if (k != K_GT)
        {
            refuse("a template parameter");
        }
    }
    scopes[s].last = decl_count;
    next();
    angle = outside;
    if (k == K_REQUIRES)
    {
        next();
        read_constraint();
    }
}

// ---------------------------------------------------------------------------
// Declarations outside bodies
// ---------------------------------------------------------------------------

// To the ; or the , that ends an initializer outside a body: it is a value, read when asked for.
static void skip_initializer(void)
{
    u32 depth = 0;
    while (k != K_SEMI && !(k == K_COMMA && depth == 0) && k != K_RBRACE && k != K_EOF)
    {
        skipped_tokens += 1;
        if (k == K_LPAREN || k == K_LBRACE || k == K_LBRACKET)
        {
            skipped_tokens += td[p] - p;
            skip_pair();
        }
        else
        {
            depth += k == K_LT && tk[p - 1u] == K_IDENT;
            depth -= depth != 0 && k == K_GT ? 1u : depth > 1 && k == K_SHR ? 2u : 0u;
            next();
        }
    }
}

static void skip_to_semi(void)
{
    while (k != K_SEMI && k != K_EOF)
    {
        if (k == K_LPAREN || k == K_LBRACE || k == K_LBRACKET)
        {
            skip_pair();
        }
        else
        {
            next();
        }
    }
    next();
}

// At the : of a constructor's initializers: moves to the body's {.
static void skip_constructor_initializers(void)
{
    next();
    bool more = true;
    while (more)
    {
        while (k != K_LPAREN && k != K_LBRACE && k != K_EOF)
        {
            next();
        }
        skip_pair();
        if (k == K_ELLIPSIS)
        {
            next();
        }
        more = k != K_LBRACE && k != K_EOF;
        // A bracket inside a base's template arguments: the initializer goes on.
        if (k == K_LBRACE && tk[done] == K_RPAREN && peek(1) != K_EOF)
        {
            more = false;
        }
    }
}

// Behind a function's declarator: records a body, or reads what stands for one. True at a definition's end.
static bool read_function_end(const Dcl* d, u32 id, u32 cls, u32 scope, u32 tparm, u32 tparms, bool templ)
{
    bool result = false;
    while (k == K_IDENT)
    {
        next(); // override, final
    }
    if (k == K_LBRACE || k == K_COLON || k == K_TRY)
    {
        const u32 begin = p;
        if (k == K_TRY)
        {
            next();
        }
        if (k == K_COLON)
        {
            skip_constructor_initializers();
        }
        u32 end = td[p];
        skip_pair();
        while (k == K_CATCH)
        {
            next();
            skip_pair();
            end = td[p];
            skip_pair();
        }
        decls[id].body = begin;
        bodies[body_count++] = (Body){ .decl = id, .begin = begin, .end = end, .scope = scope, .tparm = tparm, .parm = d->parm, .tparms = (u16)tparms, .parms = d->parms, .cls = cls, .waits = templ };
        body_tokens += end + 1u - begin;
        result = true;
    }
    else if (k == K_ASSIGN)
    {
        next();
        next(); // default, delete or 0
    }
    return result;
}

// Declarations that start with specifiers. TPARM and TPARMS are the rows of the headers before it.
static void read_simple_declaration(u32 tparm, u32 tparms)
{
    const u32 home = home_of(here);
    const bool in_class = scopes[home].kind == S_CLASS;
    const bool templ = scopes[here].kind == S_TPARMS;
    Specs s = read_specs(0, NULL);
    bool more = k != K_SEMI;
    if (!more)
    {
        // An anonymous union's members belong to the scope around it.
        const u32 t = s.type;
        if (types[t].op == T_CLASS && decls[types[t].a].name == name_count && decls[types[t].a].inner != 0)
        {
            add_link(home, 0, decls[types[t].a].inner);
            forget_chains();
        }
        next();
    }
    while (more)
    {
        const u32 mark = undo_count;
        const bool named = (s.flags & SP_NAMED) != 0;
        const Dcl d = read_declarator(s.type, in_class || named ? DC_FUNCTION : 0, named ? &s.name : NULL);
        const bool qualified = d.named && d.name.qualified;
        const u32 scope = qualified && d.name.scope != 0 ? d.name.scope : home;
        const u32 cls = scopes[scope].kind == S_CLASS ? scopes[scope].decl : 0;
        const bool wait = d.type != 0 && waits(d.type);
        const u32 name = d.named ? d.name.name : name_count;
        u8 flags = (u8)((templ || d.abbreviated ? F_TEMPLATE : 0) | (wait ? F_WAITS : 0) | ((s.flags & SP_STATIC) != 0 ? F_STATIC : 0) | ((s.flags & SP_AUTO) != 0 ? F_AUTO : 0));
        const u8 kind = (s.flags & SP_TYPEDEF) != 0 ? D_TYPEDEF : d.function ? D_FUNC : in_class && (s.flags & SP_STATIC) == 0 ? D_FIELD : D_VAR;
        const u32 id = add_decl(scope, name, kind, flags, d.named ? d.name.pos : p, d.type);
        declarators += 1;
        if (d.function)
        {
            decls[id].inner = d.parm;
            decls[id].count = d.parms;
            flags |= (s.flags & SP_AUTO) != 0 && types[types[d.type].a].op == T_AUTO ? F_AUTO : 0;
        }
        const bool hidden = (s.flags & SP_FRIEND) != 0;
        decls[id].flags |= hidden ? F_HIDDEN : 0;
        if (!hidden && !qualified)
        {
            keep_member(id);
        }
        if (d.named && !qualified && !d.name.args && !hidden)
        {
            enter(id);
        }
        bool ended = false;
        if (d.function && (s.flags & SP_TYPEDEF) == 0)
        {
            ended = read_function_end(&d, id, cls, hidden ? home : scope, tparm, tparms, templ || d.abbreviated || scopes[scope].waits);
        }
        else
        {
            if (k == K_COLON)
            {
                next();
                const Ex e = read_conditional();
                decls[id].flags |= e.waits || e.value ? F_WAITS : 0;
            }
            if (k == K_LPAREN)
            {
                skipped_tokens += td[p] - p;
                skip_pair();
            }
            if (k == K_LBRACE)
            {
                skipped_tokens += td[p] - p;
                skip_pair();
            }
            if (k == K_ASSIGN)
            {
                // A template's constant, or one that depends on it; and an array whose length its initializer gives.
                decls[id].flags |= d.type != 0 && types[d.type].op == T_ARRAY && tk[types[d.type].b + 1u] == K_RBRACKET && scopes[here].waits ? F_WAITS : 0;
                decls[id].flags |= (s.flags & SP_CONST) != 0 && scopes[here].waits ? F_VALUE : 0;
                next();
                skip_initializer();
            }
        }
        unbind(mark);
        more = false;
        if (!ended)
        {
            if (k == K_COMMA)
            {
                next();
                more = true;
            }
            else
            {
                want(K_SEMI);
            }
        }
    }
}

static void read_using(bool templ)
{
    next();
    if (k == K_NAMESPACE)
    {
        next();
        const Name n = read_name(0);
        if (n.kind == N_NAMESPACE)
        {
            add_link(home_of(here), 0, decls[n.decl].inner);
            forget_chains();
        }
        skip_attributes();
        want(K_SEMI);
    }
    else if (k == K_IDENT && (peek(1) == K_ASSIGN || peek(1) == K_LBRACKET || peek(1) == K_ATTRIBUTE))
    {
        const u32 name = td[p];
        const u32 at = p;
        next();
        skip_attributes();
        want(K_ASSIGN);
        const u32 t = read_type_id();
        const u32 id = add_decl(home_of(here), name, D_TYPEDEF, (u8)((templ ? F_TEMPLATE : 0) | (waits(t) ? F_WAITS : 0)), at, t);
        declarators += 1;
        declare(id);
        keep_member(id);
        want(K_SEMI);
    }
    else
    {
        const bool of_enum = k == K_ENUM;
        bool more = true;
        if (of_enum)
        {
            next();
        }
        while (more)
        {
            const bool type = k == K_TYPENAME;
            if (type)
            {
                next();
            }
            const Name n = read_name(type ? NF_TYPENAME : 0);
            const u32 home = home_of(here);
            if (of_enum)
            {
                add_link(home, 0, types[n.type].op == T_ENUM_TYPE ? decls[types[n.type].a].inner : 0);
                forget_chains();
            }
            else if (n.decl != 0 && !(n.kind == N_TYPE && n.name == decls[n.decl].name && scopes[decls[n.decl].scope].kind == S_CLASS && n.qualified && decls[n.decl].kind == D_TYPEDEF &&
                                       types[n.type].op == T_CLASS && decls[types[n.type].a].inner == n.scope))
            {
                const u32 id = add_decl(home, n.name, D_USING, decls[n.decl].flags, n.pos, n.type);
                decls[id].inner = n.decl;
                declare(id);
            }
            else if (n.before == n.name && n.qualified)
            {
                // The base's constructors.
            }
            else if (n.decl == 0 && n.waits)
            {
                enter(add_decl(home, n.name, D_USING_WAITS, (u8)(F_WAITS | (type ? F_USING_TYPE : 0)), n.pos, type ? n.type : 0));
            }
            else if (n.decl == 0 && type)
            {
                enter(add_decl(home, n.name, D_TYPEDEF, waits(n.type) ? F_WAITS : 0, n.pos, n.type));
            }
            if (k == K_ELLIPSIS)
            {
                next();
            }
            more = k == K_COMMA;
            if (more)
            {
                next();
            }
        }
        want(K_SEMI);
    }
}

static void read_namespace(void)
{
    const bool is_inline = k == K_INLINE;
    const u32 outer = here;
    if (is_inline)
    {
        next();
    }
    next();
    skip_attributes();
    if (k == K_IDENT && peek(1) == K_ASSIGN)
    {
        const u32 name = td[p];
        const u32 at = p;
        next();
        next();
        const Name n = read_name(0);
        if (n.kind == N_NAMESPACE)
        {
            const u32 id = add_decl(here, name, D_NAMESPACE, 0, at, 0);
            decls[id].inner = decls[n.decl].inner;
            enter(id);
        }
        want(K_SEMI);
    }
    else
    {
        do
        {
            if (k == K_SCOPE)
            {
                next();
            }
            while (k == K_INLINE)
            {
                next();
            }
            const u32 name = k == K_IDENT ? td[p] : name_count + NAME_EXTRA - 1u;
            const u32 at = p;
            if (k == K_IDENT)
            {
                next();
            }
            skip_attributes();
            u32 d = find_in(here, name);
            if (d == 0)
            {
                d = add_decl(here, name, D_NAMESPACE, 0, at, 0);
                decls[d].inner = add_scope(here, d, S_NAMESPACE, false);
                enter(d);
                if (is_inline || name > name_count)
                {
                    add_link(here, 0, decls[d].inner);
                    forget_chains();
                }
            }
            here = decls[d].inner;
        } while (k == K_SCOPE);
        if (k != K_LBRACE)
        {
            refuse("a namespace's {");
        }
        const u32 end = td[p];
        next();
        while (p < end)
        {
            read_outer(end);
        }
        next();
        here = outer;
    }
}

static void read_declaration(void)
{
    const u32 outer = here;
    const u32 mark = undo_count;
    switch (k)
    {
        case K_SEMI: next(); break;
        case K_NAMESPACE: read_namespace(); break;
        case K_USING: read_using(false); break;
        case K_STATIC_ASSERT:
            next();
            skipped_tokens += td[p] - p;
            skip_pair();
            want(K_SEMI);
            break;
        case K_PUBLIC: case K_PRIVATE: case K_PROTECTED: next(); want(K_COLON); break;
        case K_ASM: skip_attributes(); want(K_SEMI); break;
        case K_EXTENSION: next(); read_declaration(); break;
        case K_INLINE:
            if (peek(1) == K_NAMESPACE)
            {
                read_namespace();
            }
            else
            {
                read_simple_declaration(0, 0);
            }
            break;
        case K_EXTERN:
            if (peek(1) == K_LIT_STR)
            {
                next();
                next();
                if (k == K_LBRACE)
                {
                    const u32 end = td[p];
                    next();
                    while (p < end)
                    {
                        read_outer(end);
                    }
                    next();
                }
                else
                {
                    read_declaration();
                }
            }
            else if (peek(1) == K_TEMPLATE)
            {
                skip_to_semi();
            }
            else
            {
                read_simple_declaration(0, 0);
            }
            break;
        case K_TEMPLATE:
            if (peek(1) != K_LT)
            {
                skip_to_semi(); // an explicit instantiation
            }
            else
            {
                const u32 first = decl_count;
                bool any = false;
                while (k == K_TEMPLATE)
                {
                    if (peek(2) == K_GT)
                    {
                        next();
                        next();
                        next();
                    }
                    else
                    {
                        read_template_header();
                        any = true;
                    }
                }
                const u32 count = decl_count - first;
                skip_attributes();
                if (k == K_USING)
                {
                    read_using(any);
                }
                else if (k == K_CONCEPT)
                {
                    next();
                    const u32 id = add_decl(home_of(here), td[p], D_CONCEPT, F_TEMPLATE, p, B_BOOL);
                    enter(id);
                    next();
                    want(K_ASSIGN);
                    read_expression();
                    want(K_SEMI);
                }
                else
                {
                    read_simple_declaration(first, count);
                }
            }
            break;
        default: read_simple_declaration(0, 0); break;
    }
    unbind(mark);
    here = outer;
}
