// buster#6135, X0.2: a reader for C++ declarations and function bodies, as the design describes it but without overload
// resolution, deduction, conversions, constant values or instantiation. It reads the preprocessed tape alone. For every
// expression in a template it decides whether its meaning waits for the arguments, by the declared types, and settles the
// rest: the names' declarations and the types. Throwaway measuring code.
//
//   read check TAPE OUT     reads the unit and every body, and writes each expression's answer to OUT (built with -DCHECK=1)
//   read time TAPE KEY ...  times the passes (read_time.h)
#include <setjmp.h>
#include <sys/wait.h>
#include "read_base.h"

#ifndef CHECK
#define CHECK 0
#endif
// 0: an expression waits by the standard's rule, which the design uses ([temp.dep.expr], [temp.dep.constexpr]). 1: also
// where clang is more cautious, so that nothing that clang lets wait is taken for settled: the rule for the timings.
#ifndef CAREFUL
#define CAREFUL 1
#endif
#ifndef WRITE
#define WRITE 1
#endif
// 1: X0.5's cost of a pause (read_pause.h).
#ifndef PAUSE
#define PAUSE 0
#endif
// 1: X0.5's record of what is read of the tapes, in order, and what the tables hold at the end (read_trace.h).
#ifndef TRACE
#define TRACE 0
#endif
// 1: at each lookup, the lines are fetched where a name further on will be looked for.
#ifndef AHEAD
#define AHEAD 0
#endif

typedef struct Ex Ex;
struct Ex
{
    u32 type;
    u32 decl;
    u32 begin;
    bool waits;
    bool value;
    u8 kind;
};
enum { X_PLAIN, X_FUNCTIONS, X_LIST };

// How an instantiation is made: by reading the tokens again, by reading them with what the definition settled in a table
// beside them, or from the definition's own typed tape and member rows, where what waits is marked.
#define METHOD_READ 0
#define METHOD_SIDE 1
#define METHOD_TAPE 2
#ifndef METHOD
#define METHOD METHOD_READ
#endif

// The typed tape's operations; one that waits has the top bit.
enum
{
    O_NAME = 1, O_CONST, O_THIS, O_MEMBER, O_CALL, O_INDEX, O_UNARY, O_BINARY, O_ASSIGN, O_CONDITIONAL, O_CAST, O_MAKE, O_NEW, O_DELETE, O_THROW, O_SIZEOF, O_LAMBDA, O_FOLD,
    O_DECLARE, O_BRANCH, O_RETURN, O_WAITS = 0x80,
};
enum { NOTE_NAME, NOTE_LITERAL, NOTE_MEMBER, NOTE_CALL, NOTE_OPERATOR, NOTE_CAST, NOTE_MAKE, NOTE_LIST, NOTE_LAMBDA, NOTE_THIS, NOTE_OTHER, NOTE_PARAMETER };

static u8* out_op;
static u32* out_type;
static u32* out_arg;
static u32 out_count;
static bool muted;       // a trial read: nothing is written
static bool writing = true;
static bool body_waits;  // the body being read is a template's
static u32 this_type;
static u32 string_type;
static bool value_seen;
static u32 chosen;       // settled calls, conversions and operators whose overload would have to be chosen
static u32 calls_read[2];
static u32 names_read[2];
static u32 arguments;
static u32 statements;
static u32 declarators;
static u32 skipped_tokens; // initializers and the like, left out of declarations
static u32 body_tokens;
static u32 word_final;
static u32 chain_epoch = 1;
static u32* chain_made;
static bool rereading;   // a class template's members for new arguments: their names are the pattern's
static const u8* bad_body;

// On the typed tape an entry waits if its type or its value does.
#define MARK(e, op) ((e).waits || (e).value ? (u8)((op) | O_WAITS) : (u8)(op))

static inline void emit(u8 op, u32 type, u32 arg)
{
    if (WRITE && writing && !muted)
    {
        out_op[out_count] = op;
        out_type[out_count] = type;
        out_arg[out_count] = arg;
        out_count += 1;
    }
}

typedef struct Note Note;
struct Note
{
    u32 begin;
    u32 end;
    u32 decl;
    u8 kind;
    u8 waits;
    u8 value;
};
#if CHECK
static Note* notes;
static u32 noted;
#endif

static inline void note(u32 begin, u32 end, u8 kind, bool waits, bool value, u32 decl)
{
#if CHECK
    if (!muted)
    {
        notes[noted++] = (Note){ begin, end, decl != 0 ? decls[decl].pos : UINT32_MAX, kind, waits, value };
    }
#else
    (void)begin; (void)end; (void)kind; (void)waits; (void)value; (void)decl;
#endif
}

static u32* member_types; // of the class being read, or of all classes for the template tape
static u32 member_count;
static u32 member_first;
static u32 verbose;
static COLD void refuse_note(const char* why);

static Ex read_expression(void);
static Ex read_assignment(void);
static Ex read_conditional(void);
static Ex read_braced(void);
static bool read_arguments(void);
static void read_initializer_value(void);
static void read_primary_only(void);
static void read_handlers(void);
static Ex read_parenthesized_operand(void);
static u32 read_conversion_type(void);
static bool opens_type_suffix(void);
static bool opens_type_suffix_at(u32 n);
static bool member_pointer_at(u32 at);
static u32 find_qualified(u32 scope, u32 name);
static void read_member(u32 end);
static void read_outer(u32 end);
static void read_local_bodies(u32 first);
static u32 read_class(u32 flags);
static u32 read_enum(void);

#include "read_trace.h"
#include "read_names.h"
#include "read_keep.h"
#include "read_decls.h"
#include "read_exprs.h"

static COLD void refuse_note(const char* why)
{
    if (verbose != 0 && !muted)
    {
        fprintf(stderr, "token %u: %s:", p, why);
        for (u32 i = p > 8 ? p - 8 : 0; i < p + 6 && i < tn; i += 1)
        {
            if (i == p)
            {
                fprintf(stderr, " >>>");
            }
            if (tk[i] == K_IDENT)
            {
                fprintf(stderr, " %.*s", (int)(name_at[td[i] + 1] - name_at[td[i]]), name_text + name_at[td[i]]);
            }
            else
            {
                static const char* const words[] = {
#define X(name, text) text,
                    X0_KEYWORDS(X)
#undef X
                };
                static const char marks[] = "(){}[];,:?.>~###=+-*/%&|^<>|&|^&=!<<>><>+-*/%!-+";
                const u8 kind = tk[i];
                if (kind >= K_KW)
                {
                    fprintf(stderr, " %s", words[kind - K_KW] != NULL ? words[kind - K_KW] : "__trait");
                }
                else if (kind >= 16 && kind < 64)
                {
                    fprintf(stderr, " %c", marks[kind - 16]);
                }
                else
                {
                    fprintf(stderr, " %s", kind == K_SCOPE ? "::" : kind == K_ELLIPSIS ? "..." : "#");
                }
            }
        }
        fprintf(stderr, "\n");
    }
}

// ---------------------------------------------------------------------------
// Going on after a refusal
// ---------------------------------------------------------------------------

typedef struct State State;
struct State
{
    u32 p, here, class_name, block, angle, undo_count, this_type;
    bool muted, body_waits;
};

static inline State save_state(void)
{
    return (State){ p, here, class_name, block, angle, undo_count, this_type, muted, body_waits };
}

static COLD void restore_state(const State* s)
{
    unbind(s->undo_count);
    here = s->here;
    class_name = s->class_name;
    block = s->block;
    angle = s->angle;
    this_type = s->this_type;
    muted = s->muted;
    body_waits = s->body_waits;
    jump(s->p);
}

// To the end of the declaration that starts here.
static COLD void skip_declaration(u32 end)
{
    bool more = true;
    while (more && p < end)
    {
        const u8 kind = k;
        if (kind == K_LPAREN || kind == K_LBRACE || kind == K_LBRACKET)
        {
            skip_pair();
            // A body ends a declaration, unless a ; or a declarator follows.
            more = !(kind == K_LBRACE && k != K_SEMI && k != K_COMMA && k != K_ASSIGN && k != K_LBRACE);
        }
        else
        {
            next();
            more = kind != K_SEMI;
        }
    }
}

// Binding at the definition: a template's body is read as soon as its class or declaration is complete.
static bool eager;
static u32 pending; // the first body not read yet
static u64 eager_tokens;

static void read_pending_bodies(void)
{
    const u32 at = p;
    const u32 used = done;
    const u32 last = body_count;
    for (u32 i = pending; i < last; i += 1)
    {
        const Body b = bodies[i];
        if (b.waits && !bad_body[i])
        {
            bodies[i].entry = out_count;
            read_body(&b);
            bodies[i].entries = out_count - bodies[i].entry;
            eager_tokens += b.end + 1u - b.begin;
        }
    }
    pending = last;
    jump(at);
    done = used;
}

static void guarded_declaration(u32 end)
{
    jmp_buf outer;
    const State s = save_state();
    memcpy(&outer, &giveup, sizeof(outer));
    if (setjmp(giveup) == 0)
    {
        read_declaration();
        if (UNLIKELY(eager) && class_name == 0 && block == 0)
        {
            read_pending_bodies();
        }
    }
    else
    {
        restore_state(&s);
        skip_declaration(end);
    }
    memcpy(&giveup, &outer, sizeof(outer));
}

static void read_member(u32 end)
{
    guarded_declaration(end);
}

static void read_outer(u32 end)
{
    guarded_declaration(end);
}

// Bodies of a class inside a function: read at once, while the function's names are bound.
static void read_local_bodies(u32 first)
{
    const u32 last = body_count;
    const u32 at = p;
    const u32 used = done;
    for (u32 i = first; i < last; i += 1)
    {
        const Body b = bodies[i];
        read_body(&b);
    }
    body_count = first;
    jump(at);
    done = used;
}

// ---------------------------------------------------------------------------
// The passes
// ---------------------------------------------------------------------------

static void load(const char* path)
{
    FILE* const f = fopen(path, "rb");
    X0TapeHeader h;
    if (f == NULL || fread(&h, sizeof(h), 1, f) != 1 || h.magic != X0_TAPE_MAGIC)
    {
        fprintf(stderr, "read: %s is no tape\n", path);
        exit(2);
    }
    const size_t kinds = (h.tokens + 3u) & ~3u;
    u8* const kind = (u8*)reserve(kinds + 4096u);
    u32* const data = (u32*)reserve((h.tokens + 1024u) * 4u);
    u32* const at = (u32*)reserve((h.names + 1u) * 4u);
    char* const text = (char*)reserve(h.bytes + 1u);
    const bool ok = fread(kind, 1, kinds, f) == kinds && fread(data, 4, h.tokens, f) == h.tokens && fread(at, 4, h.names + 1u, f) == h.names + 1u &&
                    fread(text, 1, h.bytes, f) == h.bytes;
    fclose(f);
    if (!ok)
    {
        fprintf(stderr, "read: %s is short\n", path);
        exit(2);
    }
    memset(kind + h.tokens, 0, kinds - h.tokens);
    tk = kind;
    td = data;
    tn = h.tokens;
    name_count = h.names;
    name_at = at;
    name_text = text;
    for (u32 i = 0; i < h.names; i += 1)
    {
        word_final = at[i + 1] - at[i] == 5u && memcmp(text + at[i], "final", 5) == 0 ? i : word_final;
    }
    for (u32 i = 0; i < h.tokens; i += 1)
    {
        // The library has templates with some traits' names: a trait has a ( behind it.
        kind[i] = (kind[i] == K_TRAIT || kind[i] == K_TRANSFORM) && kind[i + 1] != K_LPAREN ? K_IDENT : kind[i];
    }
}

static void prepare(void)
{
    make_tables();
    local = (Local*)reserve(((size_t)name_count + NAME_EXTRA + 1u) * sizeof(Local));
    undo = reserve(sizeof(*undo) * (1u << 16));
    bodies = (Body*)reserve(sizeof(Body) * (1u << 17));
    class_bodies = (ClassBody*)reserve(sizeof(ClassBody) * (1u << 16));
    chains = (Chain*)reserve(sizeof(Chain) * (1u << 16));
    chain_made = (u32*)reserve(4u * (1u << 16));
    specs = (Spec*)reserve(sizeof(Spec) * (1u << 16));
    out_op = (u8*)reserve(1u << 21);
    out_type = (u32*)reserve(4u << 21);
    out_arg = (u32*)reserve(4u << 21);
    member_types = (u32*)reserve(4u << 21);
    own_list = (u32*)reserve(4u * (size_t)MAX_DECLS);
    if (METHOD == METHOD_SIDE)
    {
        side_at = (u32*)reserve(((size_t)tn + 64u) * 4u);
        sides = (Side*)reserve(sizeof(Side) << 18);
    }
    if (METHOD == METHOD_TAPE)
    {
        kept_types = (u32*)reserve(4u << 18);
        made_types = (u32*)reserve(4u << 20);
        todo = (u32*)reserve(4u << 21);
        memo = (u64*)reserve(sizeof(u64) * (size_t)MAX_TYPES);
    }
    string_type = make_type(T_ARRAY, 0, make_type(T_CV, 0, B_CHAR, 0, false), 0, false);
    here = add_scope(0, 0, S_GLOBAL, false);
    // The compiler's own types and templates.
    static const char* const own_types[] = { "__builtin_va_list", "__int128_t", "__uint128_t", "__builtin_ms_va_list" };
    for (u32 n = 0; n < name_count; n += 1)
    {
        for (u32 i = 0; i < sizeof(own_types) / sizeof(own_types[0]); i += 1)
        {
            if (name_at[n + 1] - name_at[n] == strlen(own_types[i]) && memcmp(name_text + name_at[n], own_types[i], strlen(own_types[i])) == 0)
            {
                enter(add_decl(here, n, D_TYPEDEF, 0, 0, i == 1 ? B_INT128 : i == 2 ? B_UINT128 : make_type(T_POINTER, 0, B_VOID, 0, false)));
            }
        }
    }
    static const char* const own[] = { "__make_integer_seq", "__type_pack_element", "__builtin_dedup_pack", "__builtin_common_type" };
    for (u32 i = 0; i < sizeof(own) / sizeof(own[0]); i += 1)
    {
        for (u32 n = 0; n < name_count; n += 1)
        {
            if (name_at[n + 1] - name_at[n] == strlen(own[i]) && memcmp(name_text + name_at[n], own[i], strlen(own[i])) == 0)
            {
                const u32 d = add_decl(here, n, D_CLASS, F_TEMPLATE, 0, 0);
                decls[d].type = make_type(T_CLASS, 0, d, 0, false);
                enter(d);
            }
        }
    }
#if CHECK
    notes = (Note*)reserve(sizeof(Note) * (1u << 22));
#endif
}

static void read_unit(void)
{
    jump(0);
    while (p < tn)
    {
        read_outer(tn);
    }
}

#include "read_time.h"
#if PAUSE
#include "read_pause.h"
#endif

#if CHECK
static int check(const char* path)
{
    FILE* const f = fopen(path, "w");
    read_unit();
    fprintf(stderr, "declarations: %u declarators, %u bodies, %u rows, %u types, %u refused\n", declarators, body_count, decl_count, type_count, refused);
    u32 tokens = 0;
    u32 lost = 0;
    const u32 before = refused;
    const u32 count = body_count;
    for (u32 i = 0; i < count; i += 1)
    {
        const Body b = bodies[i];
        if (b.waits)
        {
            const State s = save_state();
            const u32 first = noted;
            const u32 size = b.end + 1u - b.begin;
            volatile bool read = false;
            tokens += size;
            if (setjmp(giveup) == 0)
            {
                read_body(&b);
                read = done == b.end;
            }
            if (!read)
            {
                restore_state(&s);
                body_count = count;
                lost += size;
                noted = first;
            }
            fprintf(f, "F %u %u %d\n", b.begin, b.end, read);
            for (u32 j = first; j < noted; j += 1)
            {
                const Note* const x = &notes[j];
                fprintf(f, "E %u %u %u %u %u %d\n", x->begin, x->end, x->kind, x->waits, x->value, (int)x->decl);
            }
        }
    }
    fclose(f);
    fprintf(stderr, "template bodies: %u tokens, %u in refused bodies (%u refused); names settled %u, waiting %u; calls settled %u, waiting %u; chosen %u; unfound %u\n", tokens, lost,
            refused - before, names_read[0], names_read[1], calls_read[0], calls_read[1], chosen, unfound);
    return 0;
}
#endif

int main(int argc, char** argv)
{
    int result = 2;
    verbose = getenv("X0_VERBOSE") != NULL;
    if (argc >= 4)
    {
        load(argv[2]);
        prepare();
#if CHECK
        if (strcmp(argv[1], "check") == 0)
        {
            result = check(argv[3]);
        }
#endif
        if (strcmp(argv[1], "time") == 0)
        {
            result = time_passes(argc - 3, argv + 3);
        }
#if PAUSE
        if (strcmp(argv[1], "pause") == 0)
        {
            result = time_pauses(argc - 3, argv + 3);
        }
#endif
    }
    if (result == 2)
    {
        fprintf(stderr, "usage: read check TAPE OUT | read time TAPE KEY HEADERS_KEY cold|image|digest|bind-eager|bind-late|bind-free\n");
    }
    return result;
}
