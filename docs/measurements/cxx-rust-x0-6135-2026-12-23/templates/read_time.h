// buster#6135, X0.2: the timed passes. Each process runs them once, so that nothing is learned from a pass before it.
//
//   read time TAPE KEY HEADERS_KEY cold    declarations, template definitions, plain bodies, then what clang instantiates
//   read time TAPE KEY HEADERS_KEY image   what the unit's own code instantiates beyond its headers, with everything that a
//                                          header image would hold made before the clock starts, and none of it in the caches
#include "counters.h"

typedef struct Instance Instance;
struct Instance
{
    u32 at; // a row of bodies or class_bodies
    bool cls;
};

typedef struct Instances Instances;
struct Instances
{
    Instance* row;
    u32 count;
    u32 unread; // of patterns this prototype refused
};

static int by_value(const void* a, const void* b)
{
    const u64 x = *(const u64*)a;
    const u64 y = *(const u64*)b;
    return x < y ? -1 : x > y;
}

static bool has(const u64* sorted, u32 n, u64 value)
{
    return n != 0 && bsearch(&value, sorted, n, sizeof(u64), by_value) != NULL;
}

// The hashes of what a key's unit instantiates, sorted.
static u64* read_hashes(const char* path, u32* count)
{
    FILE* const f = fopen(path, "r");
    static char line[1u << 16];
    u64* const list = (u64*)malloc(sizeof(u64) << 17);
    u32 n = 0;
    while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    {
        char kind;
        int id;
        unsigned long long hash;
        if (sscanf(line, "I %c %d %llx", &kind, &id, &hash) == 3)
        {
            list[n++] = hash;
        }
    }
    if (f == NULL)
    {
        perror(path);
        exit(2);
    }
    fclose(f);
    qsort(list, n, sizeof(u64), by_value);
    *count = n;
    return list;
}

// What a key says is instantiated, in clang's order, without what OTHER has.
static Instances read_instances(const char* path, const u64* other, u32 others)
{
    static char line[1u << 16];
    u32* const body_at = (u32*)calloc(tn + 1u, 4u);
    u32* const class_at = (u32*)calloc(tn + 1u, 4u);
    u32* const place = (u32*)malloc(4u << 17);
    u32* const class_place = (u32*)malloc(4u << 17);
    Instances r = { .row = (Instance*)malloc(sizeof(Instance) << 17) };
    for (u32 i = 0; i < body_count; i += 1)
    {
        body_at[bodies[i].begin] = i + 1u;
    }
    for (u32 i = 0; i < class_body_count; i += 1)
    {
        class_at[class_bodies[i].begin] = i + 1u;
    }
    FILE* const f = fopen(path, "r");
    while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    {
        unsigned id;
        int first;
        int last;
        char kind;
        int of;
        unsigned long long hash;
        if (sscanf(line, "F %u %d %d", &id, &first, &last) == 3)
        {
            place[id] = first < 0 ? 0 : body_at[first];
        }
        else if (sscanf(line, "C %u %d %d", &id, &first, &last) == 3)
        {
            class_place[id] = first < 0 ? 0 : class_at[first];
        }
        else if (sscanf(line, "I %c %d %llx", &kind, &of, &hash) == 3 && of >= 0 && !has(other, others, hash))
        {
            const u32 at = kind == 'F' ? place[of] : class_place[of];
            if (at == 0 || (kind == 'F' && bad_body[at - 1u]))
            {
                r.unread += 1;
            }
            else
            {
                r.row[r.count++] = (Instance){ .at = at - 1u, .cls = kind == 'C' };
            }
        }
    }
    if (f == NULL)
    {
        perror(path);
        exit(2);
    }
    fclose(f);
    return r;
}

// Reads bodies whose WAITS is the given one. Bodies that the prototype refuses were found out before the clock runs.
static bool late; // names bound after the whole unit is declared, but only to what stands before them

static u64 read_bodies(bool wait)
{
    const u32 count = body_count;
    u64 tokens = 0;
    // Only the methods that keep a definition's entries have a use for them. A plain body's are its code.
    writing = !wait || METHOD != METHOD_READ;
    for (u32 i = 0; i < count; i += 1)
    {
        const Body b = bodies[i];
        if ((b.waits != 0) == wait && !bad_body[i])
        {
            bodies[i].entry = out_count;
            limit = late ? b.begin : UINT32_MAX;
            if (late)
            {
                const State state = save_state();
                if (setjmp(giveup) == 0)
                {
                    read_body(&b);
                }
                else
                {
                    restore_state(&state);
                    out_count = bodies[i].entry;
                }
            }
            else
            {
                read_body(&b);
            }
            bodies[i].entries = out_count - bodies[i].entry;
            TRACE_RANGE(1, bodies[i].entry, out_count);
            tokens += b.end + 1u - b.begin;
        }
    }
    limit = UINT32_MAX;
    writing = true;
    return tokens;
}

#if TRACE
// What the tables hold at the end, in bytes.
static void print_tables(void)
{
    printf("inside\t%u\n", inside_types);
    u32 sym_lines = 0;
    u32 sym_rows = 0;
    u32 lines = 0;
    for (u32 i = 0; i < SYM_LINES; i += 1)
    {
        sym_lines += syms[i].full != 0;
        sym_rows += syms[i].full;
    }
    for (u32 i = 0; i < TYPE_LINES; i += 1)
    {
        lines += type_lines[i][0] != 0;
    }
    printf("tables\ttape=%zu\tnames=%zu\tlocals=%zu\tdeclarations=%zu\tscopes=%zu\tlinks=%zu\tchains=%zu\tlookup=%zu\ttypes=%zu\ttype_lookup=%zu\tspecializations=%zu\tbodies=%zu\tclasses=%zu\t"
           "typed_entries=%zu\tmember_types=%zu\tlookup_rows=%u\n",
           (size_t)tn * 5u, (size_t)name_at[name_count] + 4u * (size_t)name_count, (size_t)name_count * sizeof(Local), decl_count * sizeof(Decl), scope_count * sizeof(Scope), link_count * sizeof(Link),
           chain_count * sizeof(Chain), (size_t)sym_lines * 64u, type_count * sizeof(Type), (size_t)lines * 64u, spec_count * sizeof(Spec), body_count * sizeof(Body), class_body_count * sizeof(ClassBody),
           (size_t)out_count * 9u, (size_t)(METHOD == METHOD_TAPE ? kept_count + made_count : member_count) * 4u, sym_rows);
}
#endif

// A class template's members again, for new arguments: new types, found through the pattern's names.
static void reread_class(const ClassBody* c)
{
    const u32 bodies_before = body_count;
    const u32 classes_before = class_body_count;
    here = c->parent;
    rereading = true;
    jump(c->head);
    read_class_body(c->decl, c->parent);
    rereading = false;
    body_count = bodies_before;
    class_body_count = classes_before;
}

static u32 made_up; // the first of the made-up arguments' types
static bool same_arguments;

static inline u64 class_tokens(const ClassBody* c)
{
    return c->end + 1u - c->head - c->inside;
}

// A type by what it means: a local class is declared again at each reading, so that its row's number says nothing.
static u64* type_digests;

static u64 type_digest(u32 t)
{
    if (type_digests == NULL)
    {
        type_digests = (u64*)calloc(MAX_TYPES, 8u);
    }
    if (type_digests[t] != 0)
    {
        return type_digests[t];
    }
    const Type x = types[t];
    u64 h = (1469598103934665603u ^ x.op ^ (x.extra << 8) ^ ((u64)x.waits << 40)) * 1099511628211u;
    const bool names = x.op == T_CLASS || x.op == T_ENUM_TYPE || x.op == T_SPEC || x.op == T_TEMPLATE;
    const bool wraps = x.op == T_POINTER || x.op == T_LREF || x.op == T_RREF || x.op == T_CV || x.op == T_ARRAY || x.op == T_FUNC || x.op == T_LIST || x.op == T_MEMBER_POINTER ||
                       x.op == T_PACK || x.op == T_MEMBER_NAME;
    h = (h ^ (t == 0 ? 0 : names && x.extra != 7 && !(x.op == T_SPEC && x.extra == 1) ? decls[x.a].pos : wraps && x.a != 0 ? type_digest(x.a) : x.a)) * 1099511628211u;
    h = (h ^ (x.b != 0 && (x.op == T_FUNC || x.op == T_LIST || x.op == T_SPEC || x.op == T_MEMBER_POINTER) ? type_digest(x.b) : x.b)) * 1099511628211u;
    type_digests[t] = h | 1u;
    return h | 1u;
}

static u64 reread(const Instances* r, bool cls, u64* digests)
{
    u64 tokens = 0;
    for (u32 i = 0; i < r->count; i += 1)
    {
        if (r->row[i].cls == cls)
        {
            const u32 at = r->row[i].at;
            const u32 first = out_count;
            const u32 member = METHOD == METHOD_TAPE ? made_count : member_count;
            if (cls && METHOD == METHOD_TAPE)
            {
                const ClassBody* const c = &class_bodies[at];
                const Args a = { .base = made_up + 5u * i, .self = made_up + 5u * i + 4u, .cls = c->decl, .depth = scopes[c->parent].depth, .same = same_arguments };
                copy_members(c, &a);
                tokens += class_tokens(c);
            }
            else if (cls)
            {
                const ClassBody c = class_bodies[at];
                reread_class(&c);
                tokens += class_tokens(&c);
            }
            else
            {
                const Body b = bodies[at];
                if (METHOD == METHOD_TAPE)
                {
                    const Args a = { .base = made_up + 5u * i, .self = made_up + 5u * i + 4u, .cls = b.cls, .depth = UINT16_MAX, .same = same_arguments };
                    copy_entries(&b, &a);
                }
                else
                {
                    taking = true;
                    read_body(&b);
                    taking = false;
                }
                tokens += b.end + 1u - b.begin;
            }
            if (digests != NULL)
            {
                u64 h = 1469598103934665603u;
                // What an expression in a member's type gives is left out in every method.
                for (u32 j = cls ? out_count : first; j < out_count; j += 1)
                {
                    const bool named = (out_op[j] & 0x7fu) == O_NAME || (out_op[j] & 0x7fu) == O_MEMBER || (out_op[j] & 0x7fu) == O_DECLARE;
                    // A local's row is made again at each reading: its place stands for it.
                    const u32 arg = named && out_arg[j] < decl_count ? decls[out_arg[j]].pos : out_arg[j];
                    h = (h ^ out_op[j]) * 1099511628211u;
                    h = (h ^ type_digest(out_type[j])) * 1099511628211u;
                    h = (h ^ arg) * 1099511628211u;
                }
                const u32 end = METHOD == METHOD_TAPE ? made_count : member_count;
                const u32* const list = METHOD == METHOD_TAPE ? made_types : member_types;
                for (u32 j = member; j < end; j += 1)
                {
                    h = (h ^ type_digest(list[j])) * 1099511628211u;
                }
                digests[i] = h;
                if (getenv("X0_SHOW") != NULL && (u32)atoi(getenv("X0_SHOW")) == (cls ? class_bodies[at].begin : bodies[at].begin))
                {
                    for (u32 j = first; j < out_count; j += 1)
                    {
                        fprintf(stderr, "%u: op %x type %u (op %u a %u b %u) arg %u at %u\n", j - first, out_op[j], out_type[j], types[out_type[j]].op, types[out_type[j]].a, types[out_type[j]].b, out_arg[j],
                                out_arg[j] < decl_count ? decls[out_arg[j]].pos : 0);
                    }
                    for (u32 j = member; j < end; j += 1)
                    {
                        fprintf(stderr, "member %u: type %u (op %u extra %u a %u b %u)\n", j - member, list[j], types[list[j]].op, types[list[j]].extra, types[list[j]].a, types[list[j]].b);
                    }
                    exit(0);
                }
                if (verbose > 1)
                {
                    fprintf(stderr, "%u %s at %u: %u entries, %u members, %016llx\n", i, cls ? "class" : "body", cls ? class_bodies[at].begin : bodies[at].begin, out_count - first, end - member,
                            (unsigned long long)h);
                }
            }
        }
    }
    return tokens;
}

// Settled classes to stand for the arguments: four for each instance and one for the instance itself.
static void make_arguments(u32 instances)
{
    made_up = type_count;
    for (u32 i = 0; i < 5u * instances; i += 1)
    {
        make_type(T_CLASS, 7, i, 0, false);
    }
}

// Which bodies the prototype refuses, by a trial in a child process, so that the timed one learns nothing from it.
static void find_bad_bodies(void)
{
    u8* const shared = (u8*)mmap(NULL, 1u << 20, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    const pid_t child = fork();
    if (child == 0)
    {
        read_unit();
        const u32 count = body_count;
        for (u32 i = 0; i < count; i += 1)
        {
            const Body b = bodies[i];
            const State s = save_state();
            if (setjmp(giveup) == 0)
            {
                read_body(&b);
                shared[i] = done != b.end;
            }
            else
            {
                restore_state(&s);
                shared[i] = 1;
            }
            body_count = count;
        }
        _exit(0);
    }
    int status = 0;
    waitpid(child, &status, 0);
    if (status != 0)
    {
        fprintf(stderr, "read: the trial failed\n");
        exit(1);
    }
    bad_body = shared;
}

// Faults 1 to 24: one kept entry of that operation gets a wrong type, in a body that is instantiated. 25: a wrong argument.
// 26: a member's kept type. 27 to 30: a side record's end, type, declaration and entries.
static COLD void plant_fault(u32 fault, const Instances* r)
{
    bool planted = false;
    for (u32 i = 0; !planted && METHOD != METHOD_READ && i < r->count; i += 1)
    {
        if (!r->row[i].cls && fault <= 25u)
        {
            const Body* const b = &bodies[r->row[i].at];
            // The side table uses the entries that its records have; it makes the others again.
            u8* const used = (u8*)calloc(b->entries + 1u, 1u);
            for (u32 t = b->begin; METHOD == METHOD_SIDE && t < b->end; t += 1)
            {
                const Side* const s = side_at[t] != 0 ? &sides[side_at[t]] : NULL;
                for (u32 j = s != NULL ? s->first : 0; s != NULL && j < s->last; j += 1)
                {
                    used[j - b->entry] = 1;
                }
            }
            for (u32 j = b->entry; !planted && j < b->entry + b->entries; j += 1)
            {
                if ((METHOD == METHOD_TAPE || used[j - b->entry]) && (fault <= 24u ? (out_op[j] & 0x7fu) == fault : out_op[j] == O_BINARY))
                {
                    out_type[j] ^= fault <= 24u ? 1u : 0u;
                    out_arg[j] ^= fault == 25u ? 1u : 0u;
                    planted = true;
                    fprintf(stderr, "fault in an entry's %s, operation %u\n", fault <= 24u ? "type" : "argument", out_op[j] & 0x7fu);
                }
            }
            free(used);
        }
        else if (r->row[i].cls && fault == 26u && METHOD == METHOD_TAPE && class_bodies[r->row[i].at].members > 3)
        {
            kept_types[class_bodies[r->row[i].at].kept + 2u] ^= 1u;
            planted = true;
            fprintf(stderr, "fault in a member's type\n");
        }
        else if (!r->row[i].cls && fault >= 27u && METHOD == METHOD_SIDE)
        {
            const Body* const b = &bodies[r->row[i].at];
            for (u32 t = b->begin; !planted && t < b->end; t += 1)
            {
                Side* const s = side_at[t] != 0 ? &sides[side_at[t]] : NULL;
                if (s != NULL && s->what == 1 && s->last > s->first + 1u && s->decl == 0)
                {
                    s->type ^= fault == 28u ? 1u : 0u;
                    s->last -= fault == 27u ? 1u : 0u;
                    s->first += fault == 30u ? 1u : 0u;
                    out_arg[s->first] ^= fault == 29u ? 1u : 0u;
                    planted = fault != 28u;
                    if (planted)
                    {
                        fprintf(stderr, "fault in a side record, field %u\n", fault);
                    }
                }
            }
        }
    }
}

// eager, late or free (late without a limit): declarations and template definitions together. With -digest, what each
// definition's names were bound to.
static int time_binding(const char* how)
{
    const bool digest = strstr(how, "-digest") != NULL;
    find_bad_bodies();
    eager = strncmp(how, "eager", 5) == 0;
    late = strncmp(how, "late", 4) == 0;
    writing = digest;
    x0_open_counters();
    const X0Counts a = x0_now();
    read_unit();
    const X0Counts b = x0_now();
    u64 tokens = eager_tokens;
    if (!eager)
    {
        const bool was = writing;
        tokens = read_bodies(true);
        writing = was;
    }
    const X0Counts c = x0_now();
    if (digest)
    {
        for (u32 i = 0; i < body_count; i += 1)
        {
            u64 h = 1469598103934665603u;
            for (u32 j = bodies[i].entry; bodies[i].waits && j < bodies[i].entry + bodies[i].entries; j += 1)
            {
                const u32 op = out_op[j] & 0x7fu;
                const bool named = op == O_NAME || op == O_MEMBER || op == O_DECLARE;
                h = (h ^ out_op[j]) * 1099511628211u;
#if TRACE
                // A type's row number depends on the order of reading. The check builds compare what it means.
                if (out_op[j] == (O_SIZEOF | O_WAITS))
                {
                    h = (h ^ type_digest(out_arg[j])) * 1099511628211u;
                    continue;
                }
#endif
                h = (h ^ (named && out_arg[j] < decl_count ? decls[out_arg[j]].pos : out_arg[j])) * 1099511628211u;
            }
            if (getenv("X0_SHOW") != NULL && (u32)atoi(getenv("X0_SHOW")) == bodies[i].begin)
            {
                for (u32 j = bodies[i].entry; j < bodies[i].entry + bodies[i].entries; j += 1)
                {
                    const u32 op = out_op[j] & 0x7fu;
                    const bool named = (op == O_NAME || op == O_MEMBER || op == O_DECLARE) && out_arg[j] < decl_count;
                    const u32 name = named ? decls[out_arg[j]].name : name_count;
                    fprintf(stderr, "op %x arg %u %.*s\n", out_op[j], named ? decls[out_arg[j]].pos : out_arg[j], name < name_count ? (int)(name_at[name + 1] - name_at[name]) : 0,
                            name < name_count ? name_text + name_at[name] : "");
                }
            }
            if (bodies[i].waits)
            {
                printf("%u\t%u\t%016llx\n", bodies[i].begin, bodies[i].entries, (unsigned long long)h);
            }
        }
    }
    else
    {
        x0_print("together", tokens, a, c);
        x0_print("first", tokens, a, b);
        printf("counts\ttokens=%u\trunning=%.2f\n", tn, x0_share());
    }
    return 0;
}

// Reads twice the 9700X's L3, line by line: what was in the caches isn't any more. The tables' own unused memory serves for it,
// because more memory would leave the next process without 2 MiB pages.
static void empty_caches(void)
{
    const struct { const void* memory; size_t bytes; } parts[] = {
        { out_type, (size_t)4u << 21 }, { out_arg, (size_t)4u << 21 }, { types, sizeof(Type) * (size_t)MAX_TYPES }, { decls, sizeof(Decl) * (size_t)MAX_DECLS },
    };
    u64 sum = 0;
    for (u32 i = 0; i < sizeof(parts) / sizeof(parts[0]); i += 1)
    {
        for (size_t at = 0; at < parts[i].bytes; at += 64)
        {
            sum += ((const u8*)parts[i].memory)[at];
        }
    }
    __asm__ volatile("" : : "r"(sum));
}

static int time_passes(int argc, char** argv)
{
    int result = 2;
    if (argc >= 3)
    {
        const bool image = strcmp(argv[2], "image") == 0;
        const bool binding = strncmp(argv[2], "bind-", 5) == 0;
        if (binding)
        {
            return time_binding(argv[2] + 5);
        }
        u32 others = 0;
        u64* const other = image ? read_hashes(argv[1], &others) : NULL;
        find_bad_bodies();
        // The text pass has just written the tape: it is in the caches as far as it fits.
        u64 sum = 0;
        for (u32 i = 0; i < tn; i += 16)
        {
            sum += td[i] + tk[i];
        }
        x0_open_counters();
#if TRACE
        trace_file = getenv("X0_TRACE") != NULL ? fopen(getenv("X0_TRACE"), "wb") : NULL;
#endif
        const X0Counts a = x0_now();
        read_unit();
        const X0Counts b = x0_now();
        TRACE_PASS(1);
        const u64 bodies_all = body_tokens;
        const u64 skipped = skipped_tokens;
        const u32 rows = decl_count;
        const u32 out_before = out_count;
        X0Counts c = b;
        X0Counts d = b;
        u64 defined = 0;
        u64 plain = 0;
        u32 out_defined = out_count;
        if (!image)
        {
            defined = read_bodies(true);
            c = x0_now();
            TRACE_PASS(2);
            out_defined = out_count;
            plain = read_bodies(false);
            d = x0_now();
        }
        else
        {
            if (METHOD != METHOD_READ)
            {
                read_bodies(true); // the image has the definitions' results
                out_defined = out_count;
            }
            empty_caches();
        }
        const u32 chosen_before = chosen;
        const Instances r = read_instances(argv[0], other, others);
        if (METHOD == METHOD_TAPE)
        {
            make_arguments(r.count);
        }
        const bool compare = strcmp(argv[2], "digest") == 0;
        u64* const digests = compare ? (u64*)calloc(r.count + 1u, 8u) : NULL;
        same_arguments = compare;
        if (getenv("X0_FAULT") != NULL)
        {
            plant_fault((u32)atoi(getenv("X0_FAULT")), &r);
        }
        TRACE_PASS(3);
        const X0Counts e = x0_now();
        const u64 classes = reread(&r, true, digests);
        const X0Counts f = x0_now();
        TRACE_PASS(4);
        const u32 out_reread = out_count;
        const u64 functions = reread(&r, false, digests);
        const X0Counts g = x0_now();
        const double share = x0_share();
#if TRACE
        TRACE_PASS(5);
        print_tables();
        if (trace_file != NULL)
        {
            fclose(trace_file);
        }
#endif
        if (compare)
        {
            for (u32 i = 0; i < r.count; i += 1)
            {
                printf("%u\t%c\t%u\t%016llx\n", i, r.row[i].cls ? 'C' : 'F', r.row[i].cls ? class_bodies[r.row[i].at].begin : bodies[r.row[i].at].begin, (unsigned long long)digests[i]);
            }
            return 0;
        }
        u32 class_count = 0;
        for (u32 i = 0; i < r.count; i += 1)
        {
            class_count += r.row[i].cls;
        }
        x0_print("declarations", tn - bodies_all - skipped, a, b);
        x0_print("definitions", defined, b, c);
        x0_print("plain", plain, c, d);
        x0_print("class-instances", classes, e, f);
        x0_print("function-instances", functions, f, g);
        printf("counts\ttokens=%u\tdeclarators=%u\tskipped=%llu\trows=%u\ttypes=%u\tclass_instances=%u\tfunction_instances=%u\tunread=%u\tentries_defined=%u\tentries_reread=%u\tchosen=%u\tmembers=%u\tkept_types=%u\tsides=%u\t"
               "names_settled=%u\tnames_waiting=%u\trefused=%u\tfilled=%u\twaiting_copied=%u\trunning=%.2f\tsum=%llu\n",
               tn, declarators, (unsigned long long)skipped, rows, type_count, class_count, r.count - class_count, r.unread, out_defined - out_before, out_count - out_reread,
               chosen - chosen_before, METHOD == METHOD_TAPE ? made_count : member_count, METHOD == METHOD_TAPE ? kept_count : 0, METHOD == METHOD_SIDE ? side_count : 0, names_read[0], names_read[1], refused, METHOD == METHOD_TAPE ? filled : 0, METHOD == METHOD_TAPE ? todo_count : 0, share, (unsigned long long)(sum & 1u));
        result = 0;
    }
    return result;
}
