// buster#6135, X0.2: reading expressions and statements. Included by read.c.
//
// WAITS is C++'s "type-dependent": what the expression means is known only with the arguments. VALUE is its
// "value-dependent": the type is settled and something inside waits.

static Ex read_unary(void);
static Ex read_postfix(Ex e);
static void read_statement(void);
static void read_compound(void);

static bool in_friend; // the body is a friend's, defined in a class

static inline Ex settled(u32 begin, u32 type)
{
    return (Ex){ .begin = begin, .type = type };
}

static inline u32 settle(u32 type)
{
    return type != 0 && waits(type) ? 0 : type;
}

// A type whose members this prototype can look in.
static inline bool is_class_like(u32 t)
{
    t = bare(t);
    const u32 op = types[t].op;
    return op == T_CLASS || op == T_SPEC || op == T_MEMBER_NAME || op == T_DECLTYPE || t == 0;
}

static inline bool is_arithmetic(u32 t)
{
    t = bare(t);
    return (t >= B_BOOL && t < B_COUNT) || types[t].op == T_ENUM_TYPE;
}

static u32 arithmetic(u32 a, u32 b)
{
    a = bare(a);
    b = bare(b);
    const u32 x = a >= B_COUNT || a < B_INT ? B_INT : a;
    const u32 y = b >= B_COUNT || b < B_INT ? B_INT : b;
    return x > y ? x : y;
}

// ---------------------------------------------------------------------------
// Names in expressions
// ---------------------------------------------------------------------------

// A set of functions waits if the type of one of a template class's own waits.
static bool set_waits(u32 d)
{
    bool result = false;
    for (; d != 0 && !result; d = decls[d].prev)
    {
        const u32 e = follow(d);
        const bool own = scopes[decls[e].scope].kind == S_CLASS && scopes[decls[e].scope].waits != 0;
        result = own && ((decls[e].flags & F_WAITS) != 0 || (CAREFUL && ((decls[e].flags & (F_STATIC | F_TEMPLATE)) != F_STATIC || decls[d].prev != 0)));
    }
    return result;
}

// A member that a template's class has from a settled base, through `this`: clang lets it wait.
static bool of_settled_base(const Name* n)
{
    const Decl* const x = &decls[n->decl];
    return (n->member || n->qualified) && this_type != 0 && waits(this_type) && (x->kind == D_FIELD || (x->kind == D_FUNC && (x->flags & F_STATIC) == 0)) && scopes[x->scope].kind == S_CLASS &&
           (scopes[x->scope].waits == 0 || n->foreign);
}

static Ex name_value(const Name* n)
{
    Ex e = { .begin = n->begin, .decl = n->decl, .waits = n->waits || n->args_wait };
    const u32 d = n->decl;
    if (n->kind == N_NONE || d == 0)
    {
        e.kind = X_FUNCTIONS;
        e.value = e.waits;
        emit(MARK(e, O_NAME), 0, n->name | 0x80000000u); // a name, not a row
    }
    else
    {
        const Decl* const x = &decls[d];
        e.type = x->type;
        if (n->foreign)
        {
            e.type = settle(x->type);
            e.kind = x->kind == D_FUNC ? X_FUNCTIONS : X_PLAIN;
        }
        {
            // A constant that depends on the arguments, or a member of an instance: it is reached through `this`, or is
            // the instance's own.
            const Scope* const in = &scopes[x->scope];
            e.value = (x->flags & F_VALUE) != 0 || (in->kind == S_CLASS && (in->waits || (n->member && this_type != 0 && waits(this_type) && (x->flags & F_STATIC) == 0 &&
                                                                                         (x->kind == D_FIELD || x->kind == D_FUNC))));
        }
        if (n->foreign)
        {
            e.waits = e.waits || (CAREFUL && of_settled_base(n));
        }
        else if (x->kind == D_FUNC)
        {
            e.kind = X_FUNCTIONS;
            e.waits = e.waits || set_waits(d) || (CAREFUL && of_settled_base(n));
            if ((x->flags & F_AUTO) != 0 && scopes[x->scope].waits && scopes[x->scope].kind == S_CLASS)
            {
                e.waits = true;
            }
        }
        else if (x->kind == D_CONCEPT)
        {
            e.type = B_BOOL;
            e.value = e.waits;
            e.waits = false;
        }
        else
        {
            e.waits = e.waits || (x->flags & F_WAITS) != 0 || (CAREFUL && of_settled_base(n));
        }
        e.value = e.value || e.waits;
        emit(MARK(e, O_NAME), e.type, d);
    }
    names_read[e.waits] += 1;
    note(e.begin, done, d != 0 && decls[d].kind == D_TPARM_VALUE ? NOTE_PARAMETER : NOTE_NAME, e.waits, e.value, e.kind == X_FUNCTIONS ? 0 : d);
    return e;
}

// name(...) with a type's name, and T{...}: makes a value of it.
static Ex construct(u32 begin, u32 type, bool deduced)
{
    Ex e = settled(begin, type);
    bool any = false;
    bool value = false;
    e.waits = type != 0 && waits(type);
    if (k == K_LBRACE)
    {
        const Ex list = read_braced();
        any = list.waits || list.value;
    }
    else
    {
        const bool outer_value = value_seen;
        value_seen = false;
        any = read_arguments();
        want(K_RPAREN);
        value = value_seen;
        value_seen = outer_value;
    }
    e.value = any || value || e.waits;
    e.waits = e.waits || (deduced && any);
    if (!e.waits && !any && is_class_like(type))
    {
        chosen += 1;
    }
    emit(MARK(e, O_MAKE), e.type, 0);
    note(begin, done, NOTE_MAKE, e.waits, e.value, 0);
    return e;
}

static Ex after_name(const Name* n)
{
    Ex e;
    if (n->kind == N_TYPE || n->kind == N_TEMPLATE || n->kind == N_CONSTRUCTOR)
    {
        if (k != K_LPAREN && k != K_LBRACE)
        {
            refuse("a type where a value belongs");
        }
        e = construct(n->begin, n->type, n->kind == N_TEMPLATE);
    }
    else if (n->kind == N_NAMESPACE)
    {
        refuse("a namespace where a value belongs");
    }
    else
    {
        e = name_value(n);
    }
    return e;
}

// ---------------------------------------------------------------------------
// Lists
// ---------------------------------------------------------------------------

// (a, b, ...) without its ): whether one of them waits.
static bool read_arguments(void)
{
    const u32 outside = angle;
    bool wait = false;
    angle = 0;
    next();
    while (k != K_RPAREN)
    {
        const Ex e = k == K_LBRACE ? read_braced() : read_assignment();
        wait = wait || e.waits;
        value_seen = value_seen || e.value;
        arguments += 1;
        if (k == K_ELLIPSIS)
        {
            next();
            wait = true;
        }
        if (k == K_COMMA)
        {
            next();
        }
        else if (k != K_RPAREN)
        {
            refuse("arguments");
        }
    }
    angle = outside;
    return wait;
}

static Ex read_braced(void)
{
    Ex e = settled(p, 0);
    const u32 outside = angle;
    angle = 0;
    next();
    while (k != K_RBRACE)
    {
        while (k == K_DOT || (k == K_LBRACKET && peek(1) != K_RBRACKET && peek(1) != K_AMP && peek(1) != K_ASSIGN && td[p] + 1u < tn && tk[td[p] + 1u] == K_ASSIGN))
        {
            if (k == K_DOT)
            {
                next();
                next();
            }
            else
            {
                skip_pair();
            }
            if (k == K_ASSIGN)
            {
                next();
            }
        }
        const Ex x = k == K_LBRACE ? read_braced() : read_assignment();
        e.waits = e.waits || x.waits;
        e.value = e.value || x.value;
        if (k == K_ELLIPSIS)
        {
            next();
            e.waits = true;
        }
        if (k == K_COMMA)
        {
            next();
        }
        else if (k != K_RBRACE)
        {
            refuse("a braced list");
        }
    }
    next();
    angle = outside;
    e.value = e.value || e.waits;
    e.kind = X_LIST;
    note(e.begin, done, NOTE_LIST, e.waits, e.value, 0);
    return e;
}

static void read_initializer_value(void)
{
    if (k == K_LBRACE)
    {
        read_braced();
    }
    else
    {
        read_assignment();
    }
}

// ---------------------------------------------------------------------------
// Lambdas and requires-expressions
// ---------------------------------------------------------------------------

static Ex read_lambda(void)
{
    const u32 begin = p;
    const u32 end = td[p];
    const u32 outside = angle;
    const u32 mark = undo_count;
    const u32 outer = here;
    const u32 outer_block = block;
    const bool wait = body_waits;
    angle = 0;
    next();
    while (p < end)
    {
        if (k == K_AMP || k == K_ASSIGN || k == K_COMMA || k == K_ELLIPSIS || k == K_THIS || k == K_STAR)
        {
            next();
        }
        else if (k == K_IDENT && (peek(1) == K_ASSIGN || peek(1) == K_LBRACE || peek(1) == K_LPAREN))
        {
            const u32 name = td[p];
            const u32 at = p;
            next();
            Ex e;
            if (k == K_ASSIGN)
            {
                next();
                e = k == K_LBRACE ? read_braced() : read_assignment();
            }
            else if (k == K_LBRACE)
            {
                e = read_braced();
            }
            else
            {
                e = settled(p, 0);
                e.waits = read_arguments();
                want(K_RPAREN);
            }
            bind_local(add_decl(0, name, D_VAR, e.waits ? F_WAITS : 0, at, e.type));
        }
        else if (k == K_IDENT)
        {
            const Name n = read_name(0);
            (void)name_value(&n);
        }
        else
        {
            refuse("a capture");
        }
    }
    next();
    if (k == K_LT)
    {
        // The header's own <: stand on the token before it, as for `template`.
        p -= 1;
        read_template_header();
        here = outer;
    }
    Dcl d = { 0 };
    if (k == K_LPAREN)
    {
        read_params(true, &d);
    }
    while (k == K_MUTABLE || k == K_CONSTEXPR || k == K_CONSTEVAL || k == K_STATIC)
    {
        next();
    }
    lambda_depth += 1;
    if (d.abbreviated)
    {
        body_waits = true;
    }
    read_function_tail(0);
    while (k == K_MUTABLE || k == K_CONSTEXPR)
    {
        next();
    }
    block = 1;
    read_compound();
    block = outer_block;
    lambda_depth -= 1;
    body_waits = wait;
    unbind(mark);
    here = outer;
    angle = outside;
    Ex e = settled(begin, 0);
    e.waits = wait;
    e.value = wait;
    emit(wait ? O_LAMBDA | O_WAITS : O_LAMBDA, 0, begin);
    note(begin, done, NOTE_LAMBDA, wait, wait, 0);
    return e;
}

static Ex read_requires(void)
{
    const u32 begin = p;
    const u32 mark = undo_count;
    const u32 outside = angle;
    angle = 0;
    next();
    if (k == K_LPAREN)
    {
        Dcl d = { 0 };
        read_params(true, &d);
    }
    if (k != K_LBRACE)
    {
        refuse("a requirement list");
    }
    const u32 end = td[p];
    next();
    while (p < end)
    {
        if (k == K_TYPENAME)
        {
            next();
            read_name(NF_TYPENAME);
        }
        else if (k == K_LBRACE)
        {
            next();
            read_expression();
            want(K_RBRACE);
            if (k == K_NOEXCEPT)
            {
                next();
            }
            if (k == K_ARROW)
            {
                next();
                read_name(0);
            }
        }
        else if (k == K_REQUIRES)
        {
            next();
            read_constraint();
        }
        else
        {
            read_expression();
        }
        want(K_SEMI);
    }
    next();
    unbind(mark);
    angle = outside;
    Ex e = settled(begin, B_BOOL);
    e.value = true;
    emit(O_CONST, B_BOOL, begin);
    note(begin, done, NOTE_OTHER, false, true, 0);
    return e;
}

// ---------------------------------------------------------------------------
// Primary and postfix expressions
// ---------------------------------------------------------------------------

static bool sees_fold; // an operator's operand was ...

static Ex read_parenthesized(void)
{
    const u32 begin = p;
    const u32 outside = angle;
    Ex e;
    angle = 0;
    next();
    if (k == K_LBRACE)
    {
        // A statement expression.
        const u32 mark = undo_count;
        read_compound();
        unbind(mark);
        want(K_RPAREN);
        e = settled(begin, 0);
        e.waits = body_waits;
        e.value = e.waits;
        note(begin, done, NOTE_OTHER, e.waits, e.value, 0);
    }
    else if (k == K_ELLIPSIS)
    {
        // (... op pack)
        next();
        next();
        e = read_unary();
        want(K_RPAREN);
        e = settled(begin, 0);
        e.waits = true;
        e.value = true;
        emit(O_FOLD | O_WAITS, 0, 0);
        note(begin, done, NOTE_OTHER, true, true, 0);
    }
    else
    {
        const bool outer_fold = sees_fold;
        sees_fold = false;
        e = read_expression();
        want(K_RPAREN);
        if (sees_fold)
        {
            e = settled(begin, 0);
            e.waits = true;
            e.value = true;
            emit(O_FOLD | O_WAITS, 0, 0);
        }
        sees_fold = outer_fold;
        e.begin = begin;
        note(begin, done, NOTE_OTHER, e.waits, e.value, 0);
    }
    angle = outside;
    return e;
}

// At (: a cast's type, and not a value or a value made of a type?
static bool opens_cast(void)
{
    bool result = false;
    const u8 first = peek(1);
    if (type_word(first) || first == K_IDENT || first == K_SCOPE || first == K_DECLTYPE)
    {
        const u32 at = p;
        const u32 used = done;
        const bool mute = muted;
        muted = true;
        next();
        if (first == K_IDENT || first == K_SCOPE || first == K_DECLTYPE)
        {
            const Name n = read_name(0);
            result = n.kind == N_TYPE && (k == K_RPAREN || k == K_STAR || k == K_AMP || k == K_LAND || k == K_CONST || k == K_VOLATILE || k == K_LBRACKET ||
                                          (k == K_LPAREN && (peek(1) == K_STAR || peek(1) == K_AMP || peek(1) == K_LAND)) || (k == K_SCOPE && peek(1) == K_STAR));
        }
        else if (first == K_TYPENAME)
        {
            next();
            read_name(NF_TYPENAME);
            result = k != K_LPAREN && k != K_LBRACE;
        }
        else
        {
            result = peek(1) != K_LBRACE && (peek(1) != K_LPAREN || first == K_TYPEOF || first == K_TRANSFORM || first == K_CONST || peek(2) == K_STAR || peek(2) == K_AMP);
        }
        muted = mute;
        jump(at);
        done = used;
    }
    return result;
}

static Ex read_named_cast(void)
{
    const u32 begin = p;
    next();
    if (k != K_LT)
    {
        refuse("a cast");
    }
    const u32 outside = angle;
    next();
    angle = 1;
    const u32 type = read_type_id();
    close_angle();
    angle = outside;
    const Ex x = read_parenthesized_operand();
    Ex e = settled(begin, type);
    e.waits = waits(type);
    e.value = e.waits || x.waits || x.value;
    emit(MARK(e, O_CAST), type, 0);
    note(begin, done, NOTE_CAST, e.waits, e.value, 0);
    return e;
}

// ( expression ) as part of a construct: no node of its own.
static Ex read_parenthesized_operand(void)
{
    const u32 outside = angle;
    angle = 0;
    want(K_LPAREN);
    const Ex e = read_expression();
    want(K_RPAREN);
    angle = outside;
    return e;
}

static Ex read_sizeof(void)
{
    const u32 begin = p;
    const u8 word = k;
    bool wait = false;
    u32 of = 0;
    next();
    if (k == K_ELLIPSIS)
    {
        next();
        next();
        next();
        want(K_RPAREN);
        wait = true;
    }
    else if (k == K_LPAREN && (word == K_ALIGNOF ? starts_type_at(p + 1u) : opens_cast()))
    {
        next();
        of = read_type_id();
        want(K_RPAREN);
        wait = waits(of);
    }
    else
    {
        const Ex e = read_unary();
        wait = e.waits || ((CAREFUL || word == K_NOEXCEPT) && e.value);
        of = e.type;
    }
    Ex e = settled(begin, word == K_NOEXCEPT ? B_BOOL : B_ULONG);
    e.value = wait;
    emit(MARK(e, O_SIZEOF), e.type, wait ? of : begin);
    note(begin, done, NOTE_OTHER, false, wait, 0);
    return e;
}

// A trait's or built-in's (types and values).
static Ex read_trait(u32 type)
{
    const u32 begin = p;
    const u32 outside = angle;
    bool wait = false;
    u32 of = 0;
    next();
    want(K_LPAREN);
    angle = 0;
    while (k != K_RPAREN)
    {
        if (starts_type())
        {
            const u32 t = read_type_id();
            of = waits(t) ? t : of;
            wait = wait || waits(t);
        }
        else
        {
            const Ex e = read_assignment();
            wait = wait || e.waits || e.value;
        }
        if (k == K_ELLIPSIS)
        {
            next();
            wait = true;
        }
        if (k == K_COMMA)
        {
            next();
        }
        else if (k != K_RPAREN)
        {
            refuse("a trait");
        }
    }
    next();
    angle = outside;
    Ex e = settled(begin, type);
    e.value = wait;
    emit(MARK(e, O_SIZEOF), type, wait ? of : begin);
    note(begin, done, NOTE_OTHER, false, wait, 0);
    return e;
}

static Ex read_new(u32 begin)
{
    bool wait = false;
    u32 type = 0;
    const bool outer_value = value_seen;
    value_seen = false;
    next();
    const u32 outside = angle;
    angle = 0;
    bool typed = false;
    if (k == K_LPAREN)
    {
        if (starts_type_at(p + 1u) && opens_cast())
        {
            next();
            type = read_type_id();
            want(K_RPAREN);
            typed = true;
        }
        else
        {
            wait = read_arguments();
            want(K_RPAREN);
            if (k == K_LPAREN)
            {
                next();
                type = read_type_id();
                want(K_RPAREN);
                typed = true;
            }
        }
    }
    if (!typed)
    {
        const Specs s = read_specs(0, NULL);
        type = read_declarator(s.type, DC_ABSTRACT | DC_NEW, NULL).type;
    }
    if (k == K_LPAREN)
    {
        const bool any = read_arguments();
        wait = wait || any;
        want(K_RPAREN);
    }
    else if (k == K_LBRACE)
    {
        const Ex e = read_braced();
        wait = wait || e.waits;
        value_seen = value_seen || e.value;
    }
    angle = outside;
    Ex e = settled(begin, 0);
    e.waits = type != 0 && waits(type);
    e.type = pointer_to(type);
    e.value = e.waits || wait || value_seen;
    value_seen = outer_value;
    if (!e.waits && !wait && is_class_like(type))
    {
        chosen += 1;
    }
    emit(MARK(e, O_NEW), e.type, 0);
    note(begin, done, NOTE_MAKE, e.waits, e.value, 0);
    return e;
}

static Ex read_primary(void)
{
    const u32 begin = p;
    Ex e;
    switch (k)
    {
        case K_IDENT: case K_SCOPE: case K_OPERATOR:
            if (k == K_SCOPE && (peek(1) == K_NEW || peek(1) == K_DELETE))
            {
                next();
                e = read_unary();
                e.begin = begin;
            }
            else
            {
                const Name n = read_name(0);
                e = after_name(&n);
            }
            break;
        case K_LIT_INT: next(); e = settled(begin, (td[begin] >> 31) == 0 ? B_INT : B_ULONG); emit(O_CONST, e.type, begin); note(begin, begin, NOTE_LITERAL, false, false, 0); break;
        case K_LIT_CHAR: next(); e = settled(begin, B_CHAR); emit(O_CONST, B_CHAR, begin); note(begin, begin, NOTE_LITERAL, false, false, 0); break;
        case K_LIT_FLOAT: next(); e = settled(begin, B_DOUBLE); emit(O_CONST, B_DOUBLE, begin); note(begin, begin, NOTE_LITERAL, false, false, 0); break;
        case K_LIT_STR:
        {
            const bool user = td[p] != 0;
            while (k == K_LIT_STR)
            {
                next();
            }
            e = settled(begin, user ? 0 : string_type);
            emit(O_CONST, e.type, begin);
            note(begin, done, NOTE_LITERAL, false, false, 0);
            break;
        }
        case K_TRUE: case K_FALSE: next(); e = settled(begin, B_BOOL); emit(O_CONST, B_BOOL, begin); note(begin, begin, NOTE_LITERAL, false, false, 0); break;
        case K_NULLPTR: case K_NULL_: next(); e = settled(begin, B_NULLPTR); emit(O_CONST, B_NULLPTR, begin); note(begin, begin, NOTE_LITERAL, false, false, 0); break;
        case K_FUNC: next(); e = settled(begin, string_type); e.waits = body_waits; e.value = e.waits; emit(O_CONST, string_type, begin); note(begin, begin, NOTE_OTHER, e.waits, e.value, 0); break;
        case K_THIS:
            next();
            e = settled(begin, this_type);
            e.waits = this_type != 0 && waits(this_type);
            e.value = e.waits;
            emit(e.waits ? O_THIS | O_WAITS : O_THIS, this_type, 0);
            note(begin, begin, NOTE_THIS, e.waits, e.value, 0);
            break;
        case K_LPAREN: e = read_parenthesized(); break;
        case K_LBRACKET: e = read_lambda(); break;
        case K_REQUIRES: e = read_requires(); break;
        case K_STATIC_CAST: case K_DYNAMIC_CAST: case K_CONST_CAST: case K_REINTERPRET_CAST: e = read_named_cast(); break;
        case K_TYPEID:
        {
            const bool type = starts_type_at(p + 2u) && peek(3) != K_LPAREN;
            bool wait;
            next();
            if (type)
            {
                next();
                wait = waits(read_type_id());
                want(K_RPAREN);
            }
            else
            {
                const Ex x = read_parenthesized_operand();
                wait = x.waits || x.value;
            }
            e = settled(begin, 0);
            e.value = wait;
            note(begin, done, NOTE_OTHER, false, wait, 0);
            break;
        }
        case K_TRAIT: e = read_trait(B_BOOL); break;
        case K_OFFSETOF:
        {
            next();
            next();
            const u32 t = read_type_id();
            want(K_COMMA);
            while (k != K_RPAREN)
            {
                if (k == K_LBRACKET)
                {
                    skip_pair();
                }
                else
                {
                    next();
                }
            }
            next();
            e = settled(begin, B_ULONG);
            e.value = waits(t);
            note(begin, done, NOTE_OTHER, false, e.value, 0);
            break;
        }
        case K_VA_ARG:
        {
            next();
            next();
            read_assignment();
            want(K_COMMA);
            const u32 t = read_type_id();
            want(K_RPAREN);
            e = settled(begin, t);
            e.waits = waits(t);
            e.value = e.waits;
            note(begin, done, NOTE_OTHER, e.waits, e.value, 0);
            break;
        }
        case K_BIT_CAST:
        {
            next();
            next();
            const u32 t = read_type_id();
            want(K_COMMA);
            const Ex x = read_assignment();
            want(K_RPAREN);
            e = settled(begin, t);
            e.waits = waits(t);
            e.value = e.waits || x.waits || x.value;
            note(begin, done, NOTE_CAST, e.waits, e.value, 0);
            break;
        }
        case K_DECLTYPE:
        {
            const Name n = read_name(0);
            e = after_name(&n);
            break;
        }
        case K_TYPENAME:
        {
            next();
            Name n = read_name(NF_TYPENAME);
            n.begin = begin;
            e = after_name(&n);
            break;
        }
        default:
            if (type_word(k))
            {
                // A built-in type's name makes a value: int(x), char{}.
                const bool copies = k == K_AUTO; // auto(x): x's type
                const u32 t = read_specs(0, NULL).type;
                if (k != K_LPAREN && k != K_LBRACE)
                {
                    refuse("a built-in type where a value belongs");
                }
                e = construct(begin, t, copies);
            }
            else
            {
                refuse("a value expected");
            }
            break;
    }
    return e;
}

static void read_primary_only(void)
{
    (void)read_primary();
}

static u32 result_of(const Ex* f)
{
    u32 result = 0;
    u32 t = f->type != 0 ? bare(f->type) : 0;
    t = types[t].op == T_POINTER ? bare(types[t].a) : t;
    if (types[t].op == T_FUNC && (f->kind != X_FUNCTIONS || (f->decl != 0 && decls[f->decl].prev == 0 && (decls[f->decl].flags & F_TEMPLATE) == 0)))
    {
        result = settle(types[t].a);
    }
    return result;
}

static Ex read_postfix(Ex e)
{
    bool more = true;
    while (more)
    {
        switch (k)
        {
            case K_LPAREN:
            {
                const bool named = e.kind == X_FUNCTIONS;
                const bool outer_value = value_seen;
                value_seen = false;
                const bool any = read_arguments();
                want(K_RPAREN);
                Ex r = settled(e.begin, 0);
                r.waits = e.waits || any;
                r.value = r.waits || e.value || value_seen;
                value_seen = outer_value;
                r.type = r.waits ? 0 : result_of(&e);
                chosen += !r.waits && (named || is_class_like(e.type));
                calls_read[r.waits] += 1;
                emit(MARK(r, O_CALL), r.type, 0);
                note(r.begin, done, NOTE_CALL, r.waits, r.value, 0);
                e = r;
                break;
            }
            case K_LBRACKET:
            {
                const u32 outside = angle;
                angle = 0;
                next();
                Ex i = settled(p, 0);
                if (k == K_LBRACE)
                {
                    i = read_braced();
                }
                else if (k != K_RBRACKET)
                {
                    i = read_expression();
                }
                want(K_RBRACKET);
                angle = outside;
                Ex r = settled(e.begin, 0);
                r.waits = e.waits || i.waits;
                r.value = r.waits || e.value || i.value;
                const u32 t = e.type != 0 ? bare(e.type) : 0;
                if (types[t].op == T_POINTER || types[t].op == T_ARRAY)
                {
                    r.type = settle(types[t].a);
                }
                else
                {
                    chosen += !r.waits;
                }
                emit(MARK(r, O_INDEX), r.type, 0);
                note(r.begin, done, NOTE_OPERATOR, r.waits, r.value, 0);
                e = r;
                break;
            }
            case K_DOT: case K_ARROW:
            {
                const bool arrow = k == K_ARROW;
                next();
                bool told = false;
                if (k == K_TEMPLATE)
                {
                    next();
                    told = true;
                }
                Ex r = settled(e.begin, 0);
                u32 t = e.type;
                if (arrow && t != 0)
                {
                    const u32 b = bare(t);
                    t = types[b].op == T_POINTER ? types[b].a : waits(b) ? b : 0;
                    chosen += types[b].op != T_POINTER && !e.waits;
                    // A class of its own with operator->, or an argument: what -> gives waits.
                    t = types[b].op != T_POINTER && waits(b) ? make_type(T_DECLTYPE, 2, b, 0, true) : t;
                }
                bool known = true;
                const u32 scope = t != 0 ? scope_of(t, &known) : 0;
                // In a friend that is defined in the class, clang doesn't know the class for the current one.
                const bool current = scope != 0 && types[bare(t)].op == T_CLASS && encloses(types[bare(t)].a) && !(CAREFUL && in_friend);
                const bool foreign = scope != 0 && waits(t) && !current; // a class that waits, seen from outside

                bool plain = k == K_IDENT && peek(1) != K_SCOPE;
                if (plain && peek(1) == K_LT)
                {
                    // A class's name with arguments qualifies the member.
                    const u32 d = lookup(td[p]);
                    plain = d == 0 || (decls[d].kind != D_CLASS && decls[d].kind != D_TYPEDEF);
                }
                if (plain)
                {
                    const u32 name = td[p];
                    bool open = false;
                    const u32 d = scope != 0 ? find_member(scope, name, &open) : 0;
                    next();
                    bool args_wait = false;
                    // A member that nothing here declares, because this prototype doesn't instantiate its class: name<x>( is a call.
                    if (k == K_LT && (told || (d != 0 && any_template(d)) || (d == 0 && scope != 0 && !waits(t) && (starts_type_at(p + 1u) || (peek(2) == K_GT && peek(3) == K_LPAREN)))))
                    {
                        read_template_args(&args_wait);
                    }
                    if (d != 0)
                    {
                        r.decl = d;
                        r.type = decls[d].type;
                        if (decls[d].kind == D_FUNC)
                        {
                            r.kind = X_FUNCTIONS;
                            r.waits = current && (set_waits(d) || ((decls[d].flags & F_AUTO) != 0 && scopes[decls[d].scope].waits));
                        }
                        else
                        {
                            r.waits = current && (decls[d].flags & F_WAITS) != 0;
                        }
                        // An object that waits and isn't the class itself: its members are the instance's.
                        r.waits = r.waits || args_wait || foreign || (e.waits && !current) || (CAREFUL && current && scopes[decls[d].scope].waits == 0 && e.waits);
                        r.type = r.waits ? r.type : settle(r.type);
                    }
                    else
                    {
                        r.waits = (e.waits && !(current && !open)) || args_wait || (t != 0 && waits(t) && scope == 0);
                        r.kind = X_FUNCTIONS;
                        unfound += !r.waits;
                    }
                }
                else
                {
                    // A qualified member, an operator or a destructor.
                    const u32 outer = here;
                    here = scope != 0 ? scope : here;
                    Name n = read_name(0);
                    here = outer;
                    n.decl = scope != 0 || n.qualified ? n.decl : 0;
                    r.waits = (e.waits && n.decl == 0) || n.waits || n.args_wait || (n.decl != 0 && set_waits(n.decl) && (current || n.qualified));
                    r.kind = X_FUNCTIONS;
                    r.decl = n.decl;
                    r.type = n.decl != 0 ? settle(decls[n.decl].type) : 0;
                }
                r.value = r.waits || e.waits || e.value;
                names_read[r.waits] += 1;
                emit(MARK(r, O_MEMBER), r.waits ? 0 : r.type, r.decl);
                note(r.begin, done, NOTE_MEMBER, r.waits, r.value, r.kind == X_FUNCTIONS ? 0 : r.decl);
                e = r;
                break;
            }
            case K_INC: case K_DEC:
                next();
                e.kind = X_PLAIN;
                chosen += !e.waits && is_class_like(e.type);
                emit(MARK(e, O_UNARY), e.type, K_INC);
                note(e.begin, done, NOTE_OPERATOR, e.waits, e.value, 0);
                break;
            default: more = false; break;
        }
    }
    return e;
}

static Ex read_unary_fresh(void);

static Ex read_unary(void)
{
    Ex e;
    if (has_value())
    {
        e = take_value();
    }
    else
    {
        const u32 first = out_count;
        e = read_unary_fresh();
        keep_value(&e, first);
    }
    return e;
}

static Ex read_unary_fresh(void)
{
    const u32 begin = p;
    Ex e;
    switch (k)
    {
        case K_STAR: case K_AMP: case K_PLUS: case K_MINUS: case K_LNOT: case K_BITNOT: case K_INC: case K_DEC: case K_REAL: case K_IMAG: case K_LAND:
        {
            const u8 op = k;
            next();
            if (op == K_LAND)
            {
                refuse("a label's address");
            }
            const Ex x = read_unary();
            e = x;
            e.begin = begin;
            e.kind = X_PLAIN;
            e.decl = 0;
            const u32 t = x.type != 0 ? bare(x.type) : 0;
            if (op == K_STAR)
            {
                e.type = types[t].op == T_POINTER || types[t].op == T_ARRAY ? types[t].a : 0;
                e.type = e.waits ? e.type : settle(e.type);
            }
            else if (op == K_AMP)
            {
                e.type = x.type != 0 && !x.waits ? pointer_to(x.type) : x.waits && x.type != 0 ? pointer_to(x.type) : 0;
            }
            else if (op == K_LNOT)
            {
                e.type = B_BOOL;
            }
            else if (op != K_INC && op != K_DEC)
            {
                e.type = is_arithmetic(t) ? arithmetic(t, t) : x.type;
            }
            chosen += !e.waits && op != K_AMP && is_class_like(x.type);
            emit(MARK(e, O_UNARY), e.waits ? 0 : e.type, op);
            note(begin, done, NOTE_OPERATOR, e.waits, e.value, 0);
            break;
        }
        case K_LPAREN:
            if (opens_cast())
            {
                const u32 outside = angle;
                angle = 0;
                next();
                const u32 type = read_type_id();
                want(K_RPAREN);
                angle = outside;
                Ex x;
                if (k == K_LBRACE)
                {
                    x = read_braced();
                }
                else
                {
                    x = read_unary();
                }
                e = settled(begin, type);
                e.waits = waits(type);
                e.value = e.waits || x.waits || x.value;
                emit(MARK(e, O_CAST), type, 0);
                note(begin, done, NOTE_CAST, e.waits, e.value, 0);
                e = read_postfix(e);
            }
            else
            {
                e = read_postfix(read_primary());
            }
            break;
        case K_SIZEOF: case K_ALIGNOF: case K_NOEXCEPT: e = read_sizeof(); break;
        case K_NEW: e = read_new(begin); break;
        case K_DELETE:
        {
            next();
            if (k == K_LBRACKET && peek(1) == K_RBRACKET)
            {
                next();
                next();
            }
            const Ex x = read_unary();
            e = settled(begin, B_VOID);
            e.value = x.waits || x.value;
            emit(MARK(e, O_DELETE), B_VOID, 0);
            note(begin, done, NOTE_OTHER, false, e.value, 0);
            break;
        }
        case K_EXTENSION: next(); e = read_unary(); e.begin = begin; note(begin, done, NOTE_OTHER, e.waits, e.value, 0); break;
        case K_CO_AWAIT: next(); e = read_unary(); e.begin = begin; break;
        default: e = read_postfix(read_primary()); break;
    }
    return e;
}

// ---------------------------------------------------------------------------
// Operators
// ---------------------------------------------------------------------------

static const u8 strength[K_KW] = {
    [K_LOR] = 1, [K_LAND] = 2, [K_BITOR] = 3, [K_BITXOR] = 4, [K_AMP] = 5, [K_EQ] = 6, [K_NE] = 6, [K_LT] = 7, [K_LE] = 7, [K_GT] = 7, [K_GE] = 7,
    [K_SPACESHIP] = 8, [K_SHL] = 9, [K_SHR] = 9, [K_PLUS] = 10, [K_MINUS] = 10, [K_STAR] = 11, [K_SLASH] = 11, [K_PERCENT] = 11, [K_DOTSTAR] = 12, [K_ARROWSTAR] = 12,
};

static inline u32 strength_here(void)
{
    const bool ends = angle != 0 && (k == K_GT || k == K_SHR);
    return k < K_KW && !ends ? strength[k] : 0;
}

static Ex read_operators(Ex left, u32 least)
{
    u32 s = strength_here();
    while (s >= least && s != 0)
    {
        const u8 op = k;
        next();
        if (UNLIKELY(k == K_ELLIPSIS))
        {
            // pack op ... [op value]: the parentheses around it make the fold.
            sees_fold = true;
            next();
            if (k == op)
            {
                next();
                read_operators(read_unary(), s + 1u);
            }
            left.waits = true;
        }
        else
        {
            const Ex right = read_operators(read_unary(), s + 1u);
            Ex e = settled(left.begin, 0);
            e.waits = left.waits || right.waits;
            e.value = e.waits || left.value || right.value;
            if (!e.waits)
            {
                const bool plain = is_arithmetic(left.type) && is_arithmetic(right.type);
                const u32 lt = bare(left.type);
                e.type = s <= 7 && s != 3 && s != 4 && s != 5 ? B_BOOL : plain ? s == 9 ? arithmetic(left.type, left.type) : arithmetic(left.type, right.type)
                         : types[lt].op == T_POINTER ? is_arithmetic(right.type) ? left.type : B_LONG : 0;
                chosen += !plain && (is_class_like(left.type) || is_class_like(right.type));
            }
            emit(MARK(e, O_BINARY), e.type, op);
            note(e.begin, done, NOTE_OPERATOR, e.waits, e.value, 0);
            keep_value(&e, UINT32_MAX);
            left = e;
        }
        s = strength_here();
    }
    return left;
}

static Ex read_conditional_after(Ex e)
{
    if (k == K_QUESTION)
    {
        const u32 outside = angle;
        next();
        Ex a = e;
        if (k != K_COLON)
        {
            angle = 0;
            a = read_expression();
            angle = outside;
        }
        want(K_COLON);
        const Ex b = read_assignment();
        Ex r = settled(e.begin, a.type != 0 ? a.type : b.type);
        r.waits = e.waits || a.waits || b.waits;
        r.value = r.waits || e.value || a.value || b.value;
        r.type = r.waits ? 0 : r.type;
        emit(MARK(r, O_CONDITIONAL), r.type, 0);
        note(r.begin, done, NOTE_OPERATOR, r.waits, r.value, 0);
        keep_value(&r, UINT32_MAX);
        e = r;
    }
    return e;
}

static Ex read_conditional(void)
{
    return read_conditional_after(read_operators(read_unary(), 1));
}

static Ex read_assignment_tail(Ex e)
{
    e = read_conditional_after(read_operators(e, 1));
    if (k >= K_ASSIGN && k <= K_SHR_ASSIGN)
    {
        const u8 op = k;
        next();
        if (UNLIKELY(k == K_ELLIPSIS))
        {
            sees_fold = true;
            next();
            e.waits = true;
        }
        else
        {
            const Ex right = k == K_LBRACE ? read_braced() : read_assignment();
            Ex r = settled(e.begin, e.type);
            r.waits = e.waits || right.waits;
            r.value = r.waits || e.value || right.value;
            r.type = r.waits ? 0 : e.type;
            chosen += !r.waits && is_class_like(e.type);
            emit(MARK(r, O_ASSIGN), r.type, op);
            note(r.begin, done, NOTE_OPERATOR, r.waits, r.value, 0);
            keep_value(&r, UINT32_MAX);
            e = r;
        }
    }
    return e;
}

static Ex read_assignment(void)
{
    Ex e;
    if (UNLIKELY(k == K_THROW))
    {
        const u32 begin = p;
        bool value = false;
        next();
        if (k != K_SEMI && k != K_RPAREN && k != K_COLON && k != K_COMMA)
        {
            const Ex x = read_assignment();
            value = x.waits || x.value;
        }
        e = settled(begin, B_VOID);
        e.value = value;
        emit(MARK(e, O_THROW), B_VOID, 0);
        note(begin, done, NOTE_OTHER, false, value, 0);
    }
    else
    {
        e = read_assignment_tail(read_unary());
    }
    return e;
}

static Ex read_assignment_after(Name n)
{
    return read_assignment_tail(read_postfix(after_name(&n)));
}

static Ex read_expression_tail(Ex e)
{
    while (k == K_COMMA)
    {
        next();
        if (UNLIKELY(k == K_ELLIPSIS))
        {
            sees_fold = true;
            next();
            if (k == K_COMMA)
            {
                next();
                read_assignment();
            }
            e.waits = true;
        }
        else
        {
            const Ex b = read_assignment();
            Ex r = settled(e.begin, b.type);
            r.waits = e.waits || b.waits;
            r.value = r.waits || e.value || b.value;
            emit(MARK(r, O_BINARY), r.type, K_COMMA);
            note(r.begin, done, NOTE_OPERATOR, r.waits, r.value, 0);
            e = r;
        }
    }
    return e;
}

static Ex read_expression(void)
{
    return read_expression_tail(read_assignment());
}

// ---------------------------------------------------------------------------
// Statements
// ---------------------------------------------------------------------------

// Behind a type's name at a statement's start: does a declarator follow, and not a value's arguments?
static bool declarator_follows(void)
{
    return k == K_IDENT || k == K_STAR || k == K_AMP || k == K_LAND || k == K_CONST || k == K_VOLATILE || k == K_ATTRIBUTE ||
           (k == K_LPAREN && (peek(1) == K_STAR || peek(1) == K_AMP)) || (k == K_SCOPE && peek(1) == K_STAR) || k == K_CONSTEXPR || k == K_STATIC;
}

// A declaration's declarators, with its specifiers read. RANGE stops at the : of a for over a range.
static void read_block_declarators(const Specs* s, bool range)
{
    bool more = k != K_SEMI;
    while (more)
    {
        if (k == K_LBRACKET || ((k == K_AMP || k == K_LAND) && peek(1) == K_LBRACKET))
        {
            // A structured binding.
            while (k != K_LBRACKET)
            {
                next();
            }
            const u32 first = decl_count;
            const u32 end = td[p];
            next();
            while (p < end)
            {
                if (k == K_IDENT)
                {
                    bind_local(add_decl(0, td[p], D_VAR, 0, p, 0));
                }
                next();
            }
            next();
            Ex e = settled(p, 0);
            if (k == K_ASSIGN || k == K_COLON)
            {
                next();
                e = read_assignment();
            }
            else
            {
                e.waits = k == K_LBRACE ? read_braced().waits : read_arguments();
                if (k == K_RPAREN)
                {
                    next();
                }
            }
            for (u32 i = first; i < decl_count; i += 1)
            {
                decls[i].flags |= e.waits ? F_WAITS : 0;
            }
            more = false;
        }
        else
        {
            const u32 mark = undo_count;
            const Dcl d = read_declarator(s->type, DC_BLOCK, NULL);
            unbind(mark);
            const bool wait = d.type != 0 && waits(d.type);
            const u8 kind = (s->flags & SP_TYPEDEF) != 0 ? D_TYPEDEF : d.function ? D_FUNC : D_VAR;
            const u32 id = add_decl(0, d.named ? d.name.name : name_count, kind, wait ? F_WAITS : 0, d.named ? d.name.pos : p, d.type);
            bind_local(id);
            Ex e = settled(p, 0);
            bool any = false;
            bool init = true;
            if (k == K_ASSIGN)
            {
                next();
                e = k == K_LBRACE ? read_braced() : read_assignment();
            }
            else if (k == K_LBRACE)
            {
                e = read_braced();
            }
            else if (k == K_LPAREN)
            {
                any = read_arguments();
                want(K_RPAREN);
                e.waits = any;
            }
            else if (range && k == K_COLON)
            {
                next();
                e = k == K_LBRACE ? read_braced() : read_expression();
                e.type = 0;
            }
            else
            {
                init = false;
            }
            if ((s->flags & SP_AUTO) != 0 && kind == D_VAR)
            {
                // auto takes its initializer's answer.
                decls[id].flags |= e.waits ? F_WAITS : 0;
                decls[id].type = types[bare(d.type)].op == T_AUTO ? e.waits ? 0 : e.type : d.type;
            }
            if (kind == D_VAR && types[d.type].op == T_ARRAY && tk[types[d.type].b + 1u] == K_RBRACKET && (e.waits || e.value))
            {
                decls[id].flags |= F_WAITS; // its initializer gives its length
            }
            if (((s->flags & SP_CONST) != 0 || types[d.type].op == T_LREF || types[d.type].op == T_RREF) && (e.waits || e.value))
            {
                decls[id].flags |= F_VALUE;
            }
            chosen += !e.waits && !wait && kind == D_VAR && is_class_like(d.type) && (s->flags & SP_AUTO) == 0;
            emit(wait || e.waits || e.value ? O_DECLARE | O_WAITS : O_DECLARE, d.type, id);
            (void)init;
            more = k == K_COMMA;
            if (more)
            {
                next();
            }
        }
    }
}

// A statement, a for's first part or a condition that may declare. True for a declaration.
static bool read_simple_statement(bool range)
{
    bool declares = false;
    Specs s = { 0 };
    if (has_value())
    {
        read_expression_tail(read_assignment_tail(take_value()));
        return false;
    }
    if (k == K_IDENT || (k == K_SCOPE && peek(1) != K_NEW && peek(1) != K_DELETE) || (k == K_DECLTYPE && tk[td[p + 1u] + 1u] == K_SCOPE))
    {
        const u32 first = out_count;
        const Name n = read_name(0);
        if ((n.kind == N_TYPE || n.kind == N_TEMPLATE) && (declarator_follows() || (n.kind == N_TEMPLATE && k != K_LPAREN && k != K_LBRACE)))
        {
            s = read_specs(0, &n);
            declares = true;
        }
        else if (n.kind == N_VALUE && n.decl != 0 && decls[n.decl].kind == D_CONCEPT && k == K_AUTO)
        {
            s = read_specs(0, NULL);
            declares = true;
        }
        else
        {
            Ex e = read_postfix(after_name(&n));
            keep_value(&e, first);
            read_expression_tail(read_assignment_tail(e));
        }
    }
    else if (k == K_TYPENAME)
    {
        const u32 begin = p;
        next();
        Name n = read_name(NF_TYPENAME);
        if (declarator_follows())
        {
            s = read_specs(0, &n);
            declares = true;
        }
        else
        {
            n.begin = begin;
            read_expression_tail(read_assignment_after(n));
        }
    }
    else if ((type_word(k) && !((peek(1) == K_LPAREN || peek(1) == K_LBRACE) && k != K_TYPEOF && k != K_TRANSFORM && !(peek(1) == K_LPAREN && peek(2) == K_STAR))) || k == K_STATIC ||
             k == K_CONSTEXPR || k == K_TYPEDEF || k == K_EXTERN || k == K_THREAD_LOCAL || k == K_REGISTER || k == K_CONSTINIT || k == K_INLINE || k == K_DECLTYPE || k == K_FRIEND || k == K_ALIGNAS)
    {
        s = read_specs(0, NULL);
        declares = true;
    }
    else
    {
        read_expression();
    }
    if (declares)
    {
        read_block_declarators(&s, range);
    }
    return declares;
}

static void read_condition(void)
{
    want(K_LPAREN);
    if (k == K_SEMI)
    {
        next();
    }
    read_simple_statement(false);
    if (k == K_SEMI)
    {
        next();
        read_simple_statement(false);
    }
    want(K_RPAREN);
    emit(O_BRANCH, 0, 0);
}

static void read_compound(void)
{
    const u32 end = td[p];
    const u32 mark = undo_count;
    const u32 outside = angle;
    if (k != K_LBRACE)
    {
        refuse("{ expected");
    }
    angle = 0;
    next();
    while (p < end)
    {
        read_statement();
    }
    if (p != end)
    {
        refuse("a statement past its }");
    }
    next();
    angle = outside;
    unbind(mark);
}

static void read_statement(void)
{
    statements += 1;
    switch (k)
    {
        case K_LBRACE: read_compound(); break;
        case K_SEMI: next(); break;
        case K_IF:
        {
            const u32 mark = undo_count;
            next();
            if (k == K_LNOT || k == K_CONSTEVAL)
            {
                while (k != K_LBRACE)
                {
                    next();
                }
            }
            else
            {
                if (k == K_CONSTEXPR)
                {
                    next();
                }
                read_condition();
            }
            read_statement();
            if (k == K_ELSE)
            {
                next();
                read_statement();
            }
            unbind(mark);
            break;
        }
        case K_WHILE:
        {
            const u32 mark = undo_count;
            next();
            read_condition();
            read_statement();
            unbind(mark);
            break;
        }
        case K_SWITCH:
        {
            const u32 mark = undo_count;
            next();
            read_condition();
            read_statement();
            unbind(mark);
            break;
        }
        case K_DO:
            next();
            read_statement();
            want(K_WHILE);
            read_parenthesized_operand();
            want(K_SEMI);
            break;
        case K_FOR:
        {
            const u32 mark = undo_count;
            next();
            want(K_LPAREN);
            if (k == K_SEMI)
            {
                next();
            }
            else
            {
                read_simple_statement(true);
                if (k == K_SEMI)
                {
                    next();
                }
            }
            if (k != K_RPAREN)
            {
                if (k != K_SEMI)
                {
                    read_simple_statement(true);
                }
                if (k == K_SEMI)
                {
                    next();
                    if (k != K_RPAREN)
                    {
                        read_expression();
                    }
                }
            }
            want(K_RPAREN);
            read_statement();
            unbind(mark);
            break;
        }
        case K_RETURN: case K_CO_RETURN:
            next();
            if (k == K_LBRACE)
            {
                read_braced();
            }
            else if (k != K_SEMI)
            {
                read_expression();
            }
            want(K_SEMI);
            emit(O_RETURN, 0, 0);
            break;
        case K_BREAK: case K_CONTINUE: next(); want(K_SEMI); emit(O_BRANCH, 0, 0); break;
        case K_GOTO: next(); next(); want(K_SEMI); emit(O_BRANCH, 0, 0); break;
        case K_CASE:
            next();
            read_conditional();
            if (k == K_ELLIPSIS)
            {
                next();
                read_conditional();
            }
            want(K_COLON);
            break;
        case K_DEFAULT: next(); want(K_COLON); break;
        case K_TRY:
            next();
            read_compound();
            read_handlers();
            break;
        case K_USING: read_using(false); break;
        case K_STATIC_ASSERT:
            next();
            want(K_LPAREN);
            read_assignment();
            if (k == K_COMMA)
            {
                next();
                read_assignment();
            }
            want(K_RPAREN);
            want(K_SEMI);
            break;
        case K_ASM: skip_attributes(); want(K_SEMI); break;
        case K_ATTRIBUTE: skip_attributes(); read_statement(); break;
        case K_EXTENSION: next(); read_statement(); break;
        case K_NAMESPACE: read_namespace(); break;
        case K_LBRACKET:
            if (peek(1) == K_LBRACKET)
            {
                skip_attributes();
                if (k != K_RBRACE)
                {
                    read_statement();
                }
            }
            else
            {
                read_expression();
                want(K_SEMI);
            }
            break;
        case K_IDENT:
            if (peek(1) == K_COLON)
            {
                next();
                next();
                skip_attributes();
                if (k != K_RBRACE)
                {
                    read_statement();
                }
                break;
            }
            read_simple_statement(false);
            want(K_SEMI);
            break;
        default:
            read_simple_statement(false);
            want(K_SEMI);
            break;
    }
}

static void read_handlers(void)
{
    while (k == K_CATCH)
    {
        const u32 mark = undo_count;
        next();
        want(K_LPAREN);
        if (k == K_ELLIPSIS)
        {
            next();
        }
        else
        {
            const Specs s = read_specs(0, NULL);
            const Dcl d = read_declarator(s.type, DC_MAYBE, NULL);
            if (d.named)
            {
                bind_local(add_decl(0, d.name.name, D_VAR, waits(d.type) ? F_WAITS : 0, d.name.pos, d.type));
            }
        }
        want(K_RPAREN);
        read_compound();
        unbind(mark);
    }
}

// ---------------------------------------------------------------------------
// A function's body
// ---------------------------------------------------------------------------

static void read_body(const Body* b)
{
    const bool outer_friend = in_friend;
    const u32 mark = undo_count;
    const u32 outer = here;
    const u32 outer_this = this_type;
    const u32 outer_class = class_name;
    const bool outer_waits = body_waits;
    here = b->scope;
    class_name = 0;
    body_waits = b->waits != 0;
    in_friend = (decls[b->decl].flags & F_HIDDEN) != 0;
    this_type = b->cls != 0 ? make_type(T_POINTER, 0, decls[b->cls].type, 0, waits(decls[b->cls].type)) : 0;
    for (u32 i = 0; i < b->tparms; i += 1)
    {
        const u32 d = b->tparm + i;
        if (decls[d].kind >= D_TPARM_TYPE && decls[d].kind <= D_TPARM_TEMPLATE)
        {
            bind_local(d);
        }
    }
    for (u32 i = 0; i < b->parms; i += 1)
    {
        bind_local(b->parm + i);
    }
    block += 1;
    jump(b->begin);
    if (k == K_TRY)
    {
        next();
    }
    if (k == K_COLON)
    {
        do
        {
            next();
            if (k == K_TYPENAME)
            {
                next();
            }
            const Name n = read_name(NF_TYPENAME);
            (void)n;
            if (k == K_LPAREN)
            {
                read_arguments();
                want(K_RPAREN);
            }
            else
            {
                read_braced();
            }
            emit(O_MAKE, 0, 0);
            if (k == K_ELLIPSIS)
            {
                next();
            }
        } while (k == K_COMMA);
    }
    read_compound();
    read_handlers();
    block -= 1;
    unbind(mark);
    here = outer;
    this_type = outer_this;
    class_name = outer_class;
    body_waits = outer_waits;
    in_friend = outer_friend;
}
