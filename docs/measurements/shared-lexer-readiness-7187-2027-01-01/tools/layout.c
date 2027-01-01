// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Regenerate Trial 4's symbol order and section selections from the frozen
// profiles and the two compiler objects. This independent version reads ELF
// relocation tables directly for the pinned Clang/lld x86-64 build.
// Never run a compiler or infer a rule from timings in this program.
#define _POSIX_C_SOURCE 200809L
#include <elf.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdbool.h>
#include <stdint.h>

#define BUSTER_LIMIT 8192
#define BUSTER_SLOTS 32768
#define BUSTER_LINKS 131072
#define BUSTER_STORAGE (8 * 1024 * 1024)
#define BUSTER_COUNT(a) (sizeof(a) / sizeof((a)[0]))

typedef struct Strings Strings;
struct Strings
{
    const char* data[BUSTER_LIMIT];
    size_t count;
};

typedef struct Node Node;
struct Node
{
    const char* name;
    const char* base;
    unsigned first;
    unsigned rank;
    bool function;
    bool global;
    bool lexer;
    bool include;
    bool emitted;
};

typedef struct Edge Edge;
struct Edge
{
    Node* target;
    unsigned next;
};

typedef struct Unit Unit;
struct Unit
{
    Node slots[BUSTER_SLOTS];
    Edge edges[BUSTER_LINKS];
    unsigned edge_count;
    Strings profile;
    Strings functions;
};

typedef struct Object Object;
struct Object
{
    const unsigned char* bytes;
    size_t length;
    const Elf64_Ehdr* header;
    const Elf64_Shdr* sections;
    const Elf64_Sym* symbols;
    size_t symbol_count;
    const Elf64_Shdr* strings;
};

typedef struct Tables Tables;
struct Tables
{
    Strings core;
    Strings builtins;
    Strings hot;
    size_t core_bytes;
    size_t hot_bytes;
};

static Unit direct;
static Unit optimizer;
static Tables plain_data;
static Tables opt_data;
static Strings definitions;
static Strings api;
static unsigned char storage[BUSTER_STORAGE];
static size_t used;

static void require(bool valid, const char* what)
{
    if (!valid)
    {
        fprintf(stderr, "layout: %s\n", what);
        exit(2);
    }
}

static bool starts(const char* name, const char* prefix)
{
    return strncmp(name, prefix, strlen(prefix)) == 0;
}

static const char* save(const char* text, size_t n)
{
    require(n < BUSTER_STORAGE - used, "name storage");
    char* const data = (char*)storage + used;
    memcpy(data, text, n);
    data[n] = 0;
    used += n + 1;
    return data;
}

static const char* base_name(const char* name)
{
    const char* base = name;
    if (starts(name, "_ZL"))
    {
        char* start;
        unsigned long n = strtoul(name + 3, &start, 10);
        if (n > 0 && n <= strlen(start))
        {
            base = save(start, n);
        }
    }
    return base;
}

static Node* node(Unit* u, const char* name)
{
    unsigned h = 0;
    for (const char* c = name; *c; c += 1)
    {
        h = h * 33 + (unsigned char)*c;
    }
    unsigned slot = h % BUSTER_SLOTS;
    while (u->slots[slot].name && strcmp(u->slots[slot].name, name) != 0)
    {
        slot = (slot + 1) % BUSTER_SLOTS;
        require(slot != h % BUSTER_SLOTS, "name table full");
    }
    Node* const result = u->slots + slot;
    if (!result->name)
    {
        result->name = save(name, strlen(name));
        result->base = base_name(result->name);
    }
    return result;
}

static void append(Strings* s, const char* text)
{
    require(s->count < BUSTER_LIMIT, "too many ordered names");
    s->data[s->count++] = text;
}

static int alphabetical(const void* a, const void* b)
{
    return strcmp(*(const char* const*)a, *(const char* const*)b);
}

static void sort(Strings* s)
{
    qsort(s->data, s->count, sizeof(s->data[0]), alphabetical);
}

static bool has(const char* const* names, size_t count, const char* name)
{
    bool found = false;
    for (size_t i = 0; i < count && !found; i += 1)
    {
        found = !strcmp(names[i], name);
    }
    return found;
}

static bool contains(const Strings* names, const char* name)
{
    return has(names->data, names->count, name);
}

static FILE* input(const char* path)
{
    FILE* const file = fopen(path, "r");
    require(file != NULL, path);
    return file;
}

static void read_profile(Unit* u, const char* path)
{
    FILE* const file = input(path);
    char line[2048];
    while (fgets(line, sizeof(line), file))
    {
        require(strchr(line, '\n') != NULL, path);
        line[strcspn(line, "\n")] = 0;
        Node* const n = node(u, line);
        append(&u->profile, n->name);
        n->rank = (unsigned)u->profile.count;
    }
    require(!ferror(file) && fclose(file) == 0 && u->profile.count >= 75, path);
}

// Headers supply roots. Use the existing ownership measurement for all
// lex.c definitions, including the ones that disappear after inlining.
static void read_names(const char* api_path, const char* owners_path)
{
    FILE* const file = input(api_path);
    char line[2048];
    while (fgets(line, sizeof(line), file))
    {
        require(strchr(line, '\n') != NULL, api_path);
        if (starts(line, "extern "))
        {
            const char* const name = strstr(line, " wf_");
            if (name && name < line + strcspn(line, "(["))
            {
                const size_t count = strcspn(name + 1, "([ ");
                append(&api, save(name + 1, count));
            }
        }
    }
    require(!ferror(file) && fclose(file) == 0 && api.count == 56, api_path);
    FILE* const owners = input(owners_path);
    while (fgets(line, sizeof(line), owners))
    {
        require(strchr(line, '\n') != NULL, owners_path);
        if (starts(line, "lex.c\t"))
        {
            char name[256];
            require(sscanf(line, "lex.c\t%*u\t%255s", name) == 1, owners_path);
            append(&definitions, save(name, strlen(name)));
        }
    }
    require(!ferror(owners) && fclose(owners) == 0 && definitions.count == 194, owners_path);
}

static const void* region(const Object* o, uint64_t start, uint64_t size)
{
    require(start <= o->length && size <= o->length - start, "truncated object");
    return o->bytes + start;
}

static const Elf64_Shdr* section(const Object* o, unsigned index)
{
    require(index < o->header->e_shnum, "section index");
    return o->sections + index;
}

static const char* string_at(const Object* o, const Elf64_Shdr* str, unsigned n)
{
    const char* const base = region(o, str->sh_offset, str->sh_size);
    require(n < str->sh_size && memchr(base + n, 0, str->sh_size - n), "string table");
    return base + n;
}

static const char* section_name(const Object* o, unsigned index)
{
    return string_at(o, section(o, o->header->e_shstrndx), section(o, index)->sh_name);
}

static Object load(Unit* u, const char* path)
{
    const int fd = open(path, O_RDONLY);
    struct stat s;
    require(fd >= 0 && fstat(fd, &s) == 0 && s.st_size > 0, path);
    Object o = { 0 };
    o.length = (size_t)s.st_size;
    o.bytes = mmap(NULL, o.length, PROT_READ, MAP_PRIVATE, fd, 0);
    require(o.bytes != MAP_FAILED && close(fd) == 0, path);
    o.header = region(&o, 0, sizeof(Elf64_Ehdr));
    const Elf64_Ehdr* const e = o.header;
    require(!memcmp(e->e_ident, ELFMAG, SELFMAG) && e->e_ident[EI_CLASS] == ELFCLASS64 &&
            e->e_machine == EM_X86_64 && e->e_type == ET_REL && e->e_shentsize == sizeof(Elf64_Shdr) &&
            e->e_shoff % _Alignof(Elf64_Shdr) == 0, path);
    o.sections = region(&o, e->e_shoff, e->e_shnum * sizeof(Elf64_Shdr));
    for (unsigned i = 0; i < e->e_shnum; i += 1)
    {
        const Elf64_Shdr* const sh = section(&o, i);
        if (sh->sh_type == SHT_SYMTAB)
        {
            require(!o.symbols && sh->sh_entsize == sizeof(Elf64_Sym) && sh->sh_offset % _Alignof(Elf64_Sym) == 0, path);
            o.symbols = region(&o, sh->sh_offset, sh->sh_size);
            o.symbol_count = sh->sh_size / sizeof(Elf64_Sym);
            o.strings = section(&o, sh->sh_link);
        }
    }
    require(o.symbols != NULL, path);
    for (size_t i = 0; i < o.symbol_count; i += 1)
    {
        const Elf64_Sym* const sym = o.symbols + i;
        if (ELF64_ST_TYPE(sym->st_info) == STT_FUNC && sym->st_shndx != SHN_UNDEF && sym->st_size)
        {
            Node* const n = node(u, string_at(&o, o.strings, sym->st_name));
            n->function = true;
            n->global = ELF64_ST_BIND(sym->st_info) == STB_GLOBAL;
            append(&u->functions, n->name);
        }
    }
    sort(&u->functions);
    return o;
}

static const char* text_name(const char* section)
{
    static const char* const prefixes[] = {
        ".text.unlikely.",
        ".text.hot.",
        ".text.startup.",
        ".text.exit.",
        ".text.",
    };
    const char* name = section;
    for (size_t i = 0; i < BUSTER_COUNT(prefixes); i += 1)
    {
        if (starts(section, prefixes[i]))
        {
            name = section + strlen(prefixes[i]);
            break;
        }
    }
    return name;
}

// Frozen roles. Group the paths needed to reach a declaration, without
// moving the hot expression or statement walkers to a different owner.
static const char* const startup[] = {
    "wf_cc_start",
    "wf_cc_start_c",
    "wf_cc_start_engine",
    "host_tier_start",
    "wf_cc_main",
    "wf_cc_opt_takes_operand_cold",
    "wf_cc_has_parsed_opt_flag_cold",
    "wf_cc_exec_opt_cold",
    "wf_cli_in_list",
    "wf_cc_protect",
    "wf_sys_call3",
    "strcmp",
    "memcpy",
    "memmove",
    "memset",
    "memcmp",
    "memchr",
    "strlen",
    "strncmp",
    "strrchr",
    "bcmp",
};

static const char* const libc[] = {
    "wf_cc_start_glibc",
    "wf_cc_enter_glibc",
    "wf_cc_resume",
    "main",
    "__wrap___register_frame_info",
    "__wrap___deregister_frame_info",
};

static const char* const opt_start[] = {
    "wf_opt_driver_main",
    "wf_cli_operand",
    "wf_cli_check",
    "wf_tile_lex_room_cold",
    "wf_pp_expand_tile",
    "wf_intern_t1s_miss_small",
    "wf_lower_global_decl",
    "wf_lower_global_decl_slow",
    "wf_lower_global_decl_slow_ex",
    "wf_lower_global_name_cold",
    "wf_fs_learn_phrase",
    "wf_fs_read_phrase",
    "wf_type_byte_size",
    "wf_restore_baked_scalars",
    "wf_restore_baked_small_cold",
    "wf_fs_phrase_run",
    "wf_opt_codegen_end",
};

static bool include_io(const char* name)
{
    static const char* const prefixes[] = {
        "wf_pp_handle_include",
        "wf_pp_pop_include",
        "wf_pp_resolve_include",
        "wf_pp_open_",
        "wf_pp_load_header",
        "wf_pp_push_fd",
        "wf_pp_header_fd",
        "wf_pp_init_sys_dirs",
        "wf_pp_clang_include_dir",
        "wf_pp_cur_dir_",
        "wf_pp_build_dir_bloom",
        "wf_pp_dir_bloom",
        "wf_pp_note_dir_miss",
        "wf_pp_ensure_dir_fd",
        "wf_pp_join_slash_path",
        "wf_pp_in_system_header",
        "wf_hdr_fd_done",
        "wf_vfs_",
        "wf_src_arena_",
    };
    bool matched = false;
    for (size_t i = 0; i < BUSTER_COUNT(prefixes) && !matched; i += 1)
    {
        matched = starts(name, prefixes[i]);
    }
    return matched;
}

static void visit(Unit* u, Node* n, bool includes)
{
    const bool found = includes ? n->include : n->lexer;
    if (!found && (!includes || include_io(n->name)))
    {
        if (includes)
        {
            n->include = true;
        }
        else
        {
            n->lexer = true;
        }
        if (strcmp(n->base, "wf_cc_start_glibc"))
        {
            for (unsigned i = n->first; i; i = u->edges[i].next)
            {
                visit(u, u->edges[i].target, includes);
            }
        }
    }
}

typedef struct Heat Heat;
struct Heat
{
    unsigned functions;
    unsigned first;
    bool startup;
};

// A custom executable section need not have the name of any function.
// Rank it by the earliest ranked member, including special optimizer sections.
// The zero value means that no member is in the training order.
static Heat* section_heat(const Object* o, Unit* u)
{
    Heat* const groups = calloc(o->header->e_shnum, sizeof(*groups));
    require(groups != NULL, "section rank storage");
    for (size_t i = 0; i < o->symbol_count; i += 1)
    {
        const Elf64_Sym* const s = &o->symbols[i];
        if (ELF64_ST_TYPE(s->st_info) != STT_FUNC || s->st_shndx == SHN_UNDEF || s->st_size == 0)
        {
            continue;
        }
        const unsigned id = s->st_shndx;
        require(section(o, id)->sh_flags & SHF_EXECINSTR, "function outside code");
        const Node* const n = node(u, string_at(o, o->strings, s->st_name));
        Heat* const h = &groups[id];
        h->functions += 1;
        if (n->rank && (!h->first || n->rank < h->first))
        {
            h->first = n->rank;
        }
        h->startup |= has(opt_start, BUSTER_COUNT(opt_start), n->base);
    }
    for (unsigned i = 0; i < o->header->e_shnum; i += 1)
    {
        const Heat h = groups[i];
        if (h.functions > 1)
        {
            printf("%s group %s: %u functions, first rank %u, startup %d\n",
                   u == &direct ? "direct" : "optimizer", section_name(o, i), h.functions, h.first, h.startup);
        }
    }
    return groups;
}

static void mark_table(Tables* result, const Node* from, const char* name, bool plain, const Heat* h)
{
    static const char* const builtins[] = {
        ".rodata.wf_library_builtins",
        ".rodata.wf_atomic_builtins",
        ".rodata.wf_c11_atomic_builtins",
        ".rodata.wf_sync_builtins",
        ".rodata.wf_atomic_has_builtin_cold.kw_names",
    };
    const bool related = from->lexer || (plain && (has(startup, BUSTER_COUNT(startup), from->name) ||
                                                  has(libc, BUSTER_COUNT(libc), from->name)));
    const bool intern = starts(name, ".rodata.wf_baked_id_factor") || starts(name, ".rodata.wf_baked_id_ht");
    const bool baked = starts(name, ".rodata.wf_baked_");
    if (related && (!baked || (plain && intern)) && (plain || strcmp(name, ".rodata.wf_ident_kinds")))
    {
        if (has(builtins, BUSTER_COUNT(builtins), name))
        {
            if (plain && !contains(&result->builtins, name))
            {
                append(&result->builtins, name);
            }
        }
        else if (!contains(&result->core, name))
        {
            append(&result->core, name);
        }
    }
    const bool hot = (h->first && h->first <= 75) || h->startup;
    if (!plain && hot && !contains(&result->hot, name))
    {
        append(&result->hot, name);
    }
}

// One pass over branch relocations to establish membership, then one
// over named data references. Merged literal pools are grouped separately.
static void relocations(const Object* o, Unit* u, Tables* result)
{
    Heat* const groups = result ? section_heat(o, u) : NULL;
    for (unsigned i = 0; i < o->header->e_shnum; i += 1)
    {
        const Elf64_Shdr* const rel = section(o, i);
        if (rel->sh_type != SHT_RELA || !(section(o, rel->sh_info)->sh_flags & SHF_EXECINSTR))
        {
            continue;
        }
        // Only named function sections define the frozen direct-edge graph.
        // Data heat also covers the grouped instructions in .wf_opt_*.
        if (!result && !starts(section_name(o, rel->sh_info), ".text."))
        {
            continue;
        }
        const char* const function = text_name(section_name(o, rel->sh_info));
        Node* const from = node(u, function);
        const Elf64_Rela* const entries = region(o, rel->sh_offset, rel->sh_size);
        require(rel->sh_entsize == sizeof(*entries) && rel->sh_offset % _Alignof(Elf64_Rela) == 0, "relocation table");
        for (size_t j = 0; j < rel->sh_size / sizeof(*entries); j += 1)
        {
            const Elf64_Rela* const r = entries + j;
            const size_t index = ELF64_R_SYM(r->r_info);
            require(index < o->symbol_count, "relocation symbol");
            const Elf64_Sym* const target = o->symbols + index;
            const unsigned id = target->st_shndx;
            const bool local = id != SHN_UNDEF && id < o->header->e_shnum;
            const char* const sec = local ? section_name(o, id) : "";
            if (result == NULL && ELF64_R_TYPE(r->r_info) == R_X86_64_PLT32)
            {
                const char* const dest = ELF64_ST_TYPE(target->st_info) == STT_SECTION ? text_name(sec) :
                                         string_at(o, o->strings, target->st_name);
                Node* const next = node(u, dest);
                if (starts(next->base, "wf_") || starts(next->base, "mem") || starts(next->base, "str") || starts(next->base, "bcmp"))
                {
                    require(u->edge_count + 1 < BUSTER_LINKS, "too many calls");
                    const unsigned k = ++u->edge_count;
                    u->edges[k].next = from->first;
                    u->edges[k].target = next;
                    from->first = k;
                }
            }
            else if (result && starts(sec, ".rodata.") && !starts(sec, ".rodata.cst") && !starts(sec, ".rodata.str"))
            {
                mark_table(result, from, sec, u == &direct, &groups[rel->sh_info]);
            }
        }
    }
    free(groups);
}

static void classify(const Object* o, Unit* u, Tables* result)
{
    relocations(o, u, NULL);
    for (size_t i = 0; i < u->functions.count; i += 1)
    {
        Node* const n = node(u, u->functions.data[i]);
        if ((u == &optimizer || n->global) && contains(&api, n->base))
        {
            visit(u, n, false);
        }
    }
    if (u == &direct)
    {
        visit(u, node(u, "wf_pp_handle_include_cold"), true);
    }
    relocations(o, u, result);
    size_t kept = 0;
    for (size_t i = 0; i < result->hot.count; i += 1)
    {
        const char* const name = result->hot.data[i];
        if (!contains(&result->core, name))
        {
            result->hot.data[kept++] = name;
        }
    }
    result->hot.count = kept;
    for (unsigned i = 0; i < o->header->e_shnum; i += 1)
    {
        const char* const name = section_name(o, i);
        // A single selector can match multiple sections with the same name.
        if (starts(name, ".rodata."))
        {
            if (contains(&result->core, name))
            {
                result->core_bytes += section(o, i)->sh_size;
            }
            if (contains(&result->hot, name))
            {
                result->hot_bytes += section(o, i)->sh_size;
            }
        }
    }
    sort(&result->core);
    sort(&result->builtins);
    sort(&result->hot);
    unsigned reachable = 0;
    for (unsigned i = 0; i < BUSTER_SLOTS; i += 1)
    {
        reachable += u->slots[i].lexer;
    }
    printf("%s: %zu definitions, %u reachable, %zu scanner sections (%zu bytes), %zu optimizer sections (%zu bytes)\n",
           u == &direct ? "direct" : "optimizer", u->functions.count, reachable, result->core.count, result->core_bytes, kept, result->hot_bytes);
}

// Keep direct lexer call sites (for example a #define handler) with
// the scanner's ranked functions. These calls are not ownership evidence.
static void read_handlers(const char* path)
{
    FILE* const file = input(path);
    char* line = NULL;
    size_t cap = 0;
    while (getline(&line, &cap, file) > 0)
    {
        require(strchr(line, '\n') != NULL, path);
        char* const first = line + strspn(line, " \t");
        const size_t n = strspn(first, "_0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ");
        if (first > line && starts(first, "wf_") && first[n] == '(')
        {
            first[n] = 0;
            if (!contains(&definitions, first))
            {
                append(&definitions, save(first, n));
            }
        }
    }
    free(line);
    require(!ferror(file) && fclose(file) == 0, path);
}

static void emit(FILE* f, const char* text)
{
    Node* const n = node(&direct, text);
    if (!n->emitted)
    {
        require(fprintf(f, "%s\n", text) > 0, "writing order");
        n->emitted = true;
    }
}

static void emit_set(FILE* f, const char* const* names, size_t count)
{
    for (size_t i = 0; i < count; i += 1)
    {
        emit(f, names[i]);
    }
}

static bool adjacent(const Node* n)
{
    return n->include || (n->rank && (contains(&definitions, n->name) || contains(&api, n->name)));
}

static void emit_order(const char* path)
{
    static const char* const initial[] = {
        "wf_text_pad",
        "wf_libc_late",
        "wf_libc_late_environment",
        "wf_cc_entry_sp",
        "wf_cc_envp",
        "wf_cc_resume_sp",
        "wf_cc_cli",
        "wf_opt_cli",
    };
    static const char* const scanner[] = {
        "wf_lex_tile_core",
        "wf_lex_tile",
        "wf_tile_lex_room_cold",
        "wf_tile_move",
        "wf_pp_materialize_for_tile_cold",
    };
    static const char* const small[] = {
        "wf_cli_operand",
        "wf_cli_check",
        "wf_fs_learn_phrase",
        "wf_fs_read_phrase",
        "wf_type_byte_size",
        "wf_lower_global_decl",
        "wf_lower_global_decl_slow",
        "wf_lower_global_decl_slow_ex",
        "wf_lower_global_name_cold",
    };
    FILE* const file = fopen(path, "wx");
    require(file != NULL, path);
    emit_set(file, initial, BUSTER_COUNT(initial));
    emit_set(file, startup, BUSTER_COUNT(startup));
    emit_set(file, scanner, BUSTER_COUNT(scanner));
    const Strings* const functions = &direct.functions;
    const Strings* const order = &direct.profile;
    for (size_t i = 0; i < functions->count; i += 1)
    {
        if (starts(functions->data[i], "wf_api_"))
        {
            emit(file, functions->data[i]);
        }
    }
    for (size_t i = 0; i < order->count; i += 1)
    {
        const Node* const n = node(&direct, order->data[i]);
        if (n->function && !n->lexer && !has(libc, BUSTER_COUNT(libc), n->name) && !has(small, BUSTER_COUNT(small), n->name))
        {
            emit(file, n->name);
            if (!strcmp(n->name, "wf_engine_init_ex"))
            {
                emit_set(file, small, BUSTER_COUNT(small));
            }
        }
    }
    for (size_t i = 0; i < functions->count; i += 1)
    {
        const Node* const n = node(&direct, functions->data[i]);
        if (!n->lexer && !has(libc, BUSTER_COUNT(libc), n->name))
        {
            emit(file, n->name);
        }
    }
    // Place cold functions ahead of the warm ones nearest optimizer text.
    // Equal priorities always follow symbol spelling.
    for (unsigned near = 0; near < 2; near += 1)
    {
        for (size_t i = 0; i < functions->count; i += 1)
        {
            const Node* const n = node(&direct, functions->data[i]);
            if (n->lexer && !n->rank && adjacent(n) == near && !has(libc, BUSTER_COUNT(libc), n->name))
            {
                emit(file, n->name);
            }
        }
        for (size_t i = order->count; i > 0; i -= 1)
        {
            const Node* const n = node(&direct, order->data[i - 1]);
            if (n->function && n->lexer && adjacent(n) == near && !has(libc, BUSTER_COUNT(libc), n->name))
            {
                emit(file, n->name);
            }
        }
    }
    emit(file, "wf_cli_ignored_exact");
    for (size_t i = 0; i < order->count; i += 1)
    {
        if (!node(&direct, order->data[i])->function)
        {
            emit(file, order->data[i]);
        }
    }
    for (size_t i = 0; i < BUSTER_COUNT(opt_start); i += 1)
    {
        for (size_t k = 0; k < optimizer.functions.count; k += 1)
        {
            const Node* const n = node(&optimizer, optimizer.functions.data[k]);
            if (!strcmp(n->base, opt_start[i]))
            {
                emit(file, n->name);
            }
        }
    }
    emit_set(file, optimizer.profile.data, optimizer.profile.count);
    require(!ferror(file) && !fclose(file), path);
}

static void group(FILE* out, const char* object, const Strings* names)
{
    if (names->count)
    {
        fprintf(out, "    *%s.o(", object);
        for (size_t i = 0; i < names->count; i += 1)
        {
            fprintf(out, "%s%s", i ? " " : "", names->data[i]);
        }
        fputs(")\n", out);
    }
}

static void emit_link(const char* template, const char* path)
{
    FILE* const file = input(template);
    FILE* const out = fopen(path, "wx");
    require(out != NULL, path);
    char line[2048];
    while (fgets(line, sizeof(line), file))
    {
        require(strchr(line, '\n') != NULL, template);
        if (!strcmp(line, "@SCANNERS@\n"))
        {
            group(out, "cc", &plain_data.core);
            group(out, "optimizer", &opt_data.core);
        }
        else if (!strcmp(line, "@BUILTINS@\n"))
        {
            group(out, "cc", &plain_data.builtins);
        }
        else if (!strcmp(line, "@OPTIMIZER@\n"))
        {
            group(out, "optimizer", &opt_data.hot);
        }
        else
        {
            fputs(line, out);
        }
    }
    require(!ferror(file) && fclose(file) == 0, template);
    require(!ferror(out) && fclose(out) == 0, path);
}

int main(int argc, char** argv)
{
    require(argc == 11, "layout cc.o optimizer.o cc.order opt.order lex_api.h ir-owners.txt template.ld out.order out.ld lex.c");
    read_names(argv[5], argv[6]);
    read_handlers(argv[10]);
    read_profile(&direct, argv[3]);
    read_profile(&optimizer, argv[4]);
    const Object cc = load(&direct, argv[1]);
    const Object opt = load(&optimizer, argv[2]);
    classify(&cc, &direct, &plain_data);
    classify(&opt, &optimizer, &opt_data);
    require(plain_data.core_bytes < 18000 && opt_data.hot_bytes < 60000, "section size limit");
    emit_order(argv[8]);
    emit_link(argv[7], argv[9]);
    require(!munmap((void*)cc.bytes, cc.length) && !munmap((void*)opt.bytes, opt.length), "unmap");
    return 0;
}
