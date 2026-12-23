// buster#6135, X0.4: hand-written micro-ops through the wavefront engine's own encoder, and an object writer with what C++
// needs beside the engine's: COMDAT groups, exception tables, a personality, GOT addresses, more than 65,280 sections.
// Included by the programs that write the cases' objects, behind the engine itself. Throwaway measuring code.
#ifndef X0_OBJECT_H
#define X0_OBJECT_H

typedef struct ObReloc ObReloc;
struct ObReloc
{
    uint32_t offset;
    uint32_t symbol;
    int64_t addend;
    uint32_t type;
};

typedef struct ObSection ObSection;
struct ObSection
{
    char* name;
    uint8_t* data;
    ObReloc* relocs;
    uint32_t type;
    uint32_t flags;
    uint32_t size;
    uint32_t cap;
    uint32_t align;
    uint32_t reloc_count;
    uint32_t reloc_cap;
    uint32_t group;  // the group's number, 0 for none
    uint32_t link;   // SHF_LINK_ORDER's section
    uint32_t symbol; // the section's own symbol
    uint32_t index;  // in the file
};

typedef struct ObSymbol ObSymbol;
struct ObSymbol
{
    const char* name;
    uint32_t section; // our number, 0 undefined
    uint32_t value;
    uint32_t size;
    uint8_t bind;
    uint8_t type;
    uint8_t visibility;
    uint32_t index;
};

typedef struct ObGroup ObGroup;
struct ObGroup
{
    uint32_t symbol;
    uint32_t* members;
    uint32_t count;
    uint32_t cap;
    uint32_t index;
};

// A call that may throw: the bytes between two labels, and where control goes. The side table beside the micro-ops.
typedef struct ObCall ObCall;
struct ObCall
{
    uint32_t from;
    uint32_t to;
    uint32_t pad;    // a label, or 0: the exception passes through
    uint32_t action; // 0: a cleanup; otherwise 1 + the offset of the first action record
};

typedef struct ObFn ObFn;
struct ObFn
{
    uint32_t symbol;
    uint32_t section;
    uint32_t begin; // labels
    uint32_t end;
    uint32_t saved_rbx;
    uint32_t calls;
    uint32_t call_count;
    uint32_t types;      // the caught types, in the order of their numbers
    uint32_t type_count;
    uint32_t reloc_from;
    bool table;
    uint8_t actions[64];
    uint32_t action_size;
    bool closed; // noexcept: a call outside the table's ranges ends the program
    bool bare;   // a thunk without a frame
};

static WfEngine ob_eng;
static uint32_t ob_taken;
static ObSection* ob_sections;
static uint32_t ob_section_count = 1;
static ObSymbol* ob_symbols;
static uint32_t ob_symbol_count = 1;
static ObGroup* ob_groups;
static uint32_t ob_group_count = 1;
static ObFn* ob_fns;
static uint32_t ob_fn_count;
static ObCall* ob_calls;
static uint32_t ob_call_count;
static uint32_t* ob_types;
static uint32_t ob_type_count;
static uint32_t ob_labels = 1;
static ObFn* fn;

#define OB_GOT 0x40000000u // a symbol's address from the GOT, in LOAD_RIP's symbol number

static void ob_init(uint32_t sections, uint32_t symbols)
{
    if (!wf_engine_init(&ob_eng, BUSTER_WF_SLAB_BYTES))
    {
        fprintf(stderr, "abi: the engine doesn't start\n");
        exit(2);
    }
    wf_prepare_unit_cold(&ob_eng);
    ob_eng.text_used = 0;
    ob_eng.mop_count = 0;
    ob_sections = (ObSection*)calloc(sections, sizeof(ObSection));
    ob_symbols = (ObSymbol*)calloc(symbols, sizeof(ObSymbol));
    ob_groups = (ObGroup*)calloc(sections, sizeof(ObGroup));
    ob_fns = (ObFn*)calloc(symbols, sizeof(ObFn));
    ob_calls = (ObCall*)calloc(symbols, sizeof(ObCall));
    ob_types = (uint32_t*)calloc(symbols, 4u);
}

// ---------------------------------------------------------------------------
// Symbols and sections
// ---------------------------------------------------------------------------

static uint32_t* ob_table;
#define OB_TABLE (1u << 20)

static uint32_t sym(const char* name)
{
    if (ob_table == NULL)
    {
        ob_table = (uint32_t*)calloc(OB_TABLE, 4u);
    }
    uint32_t h = 2166136261u;
    for (const char* c = name; *c != '\0'; c += 1)
    {
        h = (h ^ (uint8_t)*c) * 16777619u;
    }
    uint32_t at = (h ^ (h >> 15)) & (OB_TABLE - 1u);
    while (ob_table[at] != 0 && strcmp(ob_symbols[ob_table[at]].name, name) != 0)
    {
        at = (at + 1u) & (OB_TABLE - 1u);
    }
    if (ob_table[at] == 0)
    {
        const uint32_t id = ob_symbol_count++;
        ob_symbols[id] = (ObSymbol){ .name = strdup(name), .bind = STB_GLOBAL };
        ob_table[at] = id;
    }
    return ob_table[at];
}

static uint32_t section(const char* name, uint32_t type, uint32_t flags, uint32_t align, uint32_t group)
{
    const uint32_t id = ob_section_count++;
    const uint32_t s = ob_symbol_count++;
    ob_sections[id] = (ObSection){ .name = strdup(name), .type = type, .flags = flags | (group != 0 ? SHF_GROUP : 0u), .align = align, .group = group, .symbol = s };
    ob_symbols[s] = (ObSymbol){ .name = "", .section = id, .bind = STB_LOCAL, .type = STT_SECTION };
    if (group != 0)
    {
        ObGroup* const g = &ob_groups[group];
        if (g->count == g->cap)
        {
            g->cap = g->cap != 0 ? g->cap * 2u : 4u;
            g->members = (uint32_t*)realloc(g->members, 4u * g->cap);
        }
        g->members[g->count++] = id;
    }
    return id;
}

static uint32_t group_of(const char* name)
{
    const uint32_t id = ob_group_count++;
    ob_groups[id].symbol = sym(name);
    return id;
}

static uint32_t put(uint32_t section_id, const void* bytes, uint32_t n)
{
    ObSection* const s = &ob_sections[section_id];
    const uint32_t at = s->size;
    if (at + n > s->cap)
    {
        s->cap = (at + n) * 2u + 16u;
        s->data = (uint8_t*)realloc(s->data, s->cap);
    }
    if (bytes != NULL)
    {
        memcpy(s->data + at, bytes, n);
    }
    else
    {
        memset(s->data + at, 0, n);
    }
    s->size = at + n;
    return at;
}

static void relocate(uint32_t section_id, uint32_t offset, uint32_t symbol, int64_t addend, uint32_t type)
{
    ObSection* const s = &ob_sections[section_id];
    if (s->reloc_count == s->reloc_cap)
    {
        s->reloc_cap = s->reloc_cap != 0 ? s->reloc_cap * 2u : 4u;
        s->relocs = (ObReloc*)realloc(s->relocs, sizeof(ObReloc) * s->reloc_cap);
    }
    s->relocs[s->reloc_count++] = (ObReloc){ offset, symbol, addend, type };
}

static void define(const char* name, uint32_t section_id, uint32_t value, uint32_t size, uint8_t bind, uint8_t type)
{
    ObSymbol* const s = &ob_symbols[sym(name)];
    s->section = section_id;
    s->value = value;
    s->size = size;
    s->bind = bind;
    s->type = type;
}

static void put_u64(uint32_t s, uint64_t v)
{
    put(s, &v, 8);
}

static void put_address(uint32_t s, const char* name, int64_t addend)
{
    const uint32_t at = put(s, NULL, 8);
    relocate(s, at, sym(name), addend, R_X86_64_64);
}

// ---------------------------------------------------------------------------
// Micro-ops
// ---------------------------------------------------------------------------

enum { RAX = WF_REG_RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI, R8, R9, R10, R11 };

static void op(uint32_t code, uint32_t size, uint32_t dst, uint32_t src, uint32_t aux, uint32_t flags, int32_t imm)
{
    if (ob_eng.mop_count > 256u)
    {
        wf_encode_flush(&ob_eng);
    }
    wf_emit_mop(&ob_eng, wf_mop_pack(code, size, dst, src, aux, flags, imm));
}

static uint32_t label(void)
{
    return ob_labels++;
}

static void place(uint32_t l)
{
    op(WF_MOP_LABEL, 0, 0, 0, 0, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)l);
}

static void mov(uint32_t dst, uint32_t src) { op(WF_MOP_MOV_RR, 3, dst, src, 0, 0, 0); }
static void mov32(uint32_t dst, uint32_t src) { op(WF_MOP_MOV_RR, 2, dst, src, 0, 0, 0); }
static void movi(uint32_t dst, int32_t v) { op(WF_MOP_MOV_RI32, 3, dst, 0, 0, 0, v); }
static void load(uint32_t dst, uint32_t base, int32_t at) { op(WF_MOP_LOAD_DISP, 3, dst, base, 0, 0, at); }
static void load32(uint32_t dst, uint32_t base, int32_t at) { op(WF_MOP_LOAD_DISP, 2, dst, base, 0, 0, at); }
static void store(uint32_t base, int32_t at, uint32_t src) { op(WF_MOP_STORE_DISP, 3, src, base, 0, 0, at); }
static void store32(uint32_t base, int32_t at, uint32_t src) { op(WF_MOP_STORE_DISP, 2, src, base, 0, 0, at); }
static void lea(uint32_t dst, uint32_t base, int32_t at) { op(WF_MOP_LEA_DISP, 3, dst, base, 0, 0, at); }
static void add(uint32_t dst, uint32_t src) { op(WF_MOP_ADD_RR, 3, dst, src, 0, 0, 0); }
static void addi(uint32_t dst, int32_t v) { op(WF_MOP_ADD_RI, 3, dst, 0, 0, 0, v); }
static void andi(uint32_t dst, int32_t v) { op(WF_MOP_AND_RI, 3, dst, 0, 0, 0, v); }
static void cmpi32(uint32_t a, int32_t v) { op(WF_MOP_CMP_RI, 2, a, 0, 0, 0, v); }
static void test(uint32_t a, uint32_t b) { op(WF_MOP_TEST_RR, 3, a, b, 0, 0, 0); }
static void jump(uint32_t l) { op(WF_MOP_JMP_REL32, 2, 0, 0, 0, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)l); }
static void jcc(uint32_t cc, uint32_t l) { op(WF_MOP_JCC_REL32, 2, 0, 0, cc, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)l); }
// A symbol's address: its own (it is in this program for certain), or from the GOT (it may be a library's).
static void address(uint32_t dst, const char* name) { op(WF_MOP_LEA_RIP, 3, dst, 0, 0, BUSTER_WF_MOP_FLAG_RELOC, (int32_t)sym(name)); }
static void got(uint32_t dst, const char* name) { op(WF_MOP_LOAD_RIP, 3, dst, 0, 0, BUSTER_WF_MOP_FLAG_RELOC, (int32_t)(sym(name) | OB_GOT)); }
static void call(const char* name) { op(WF_MOP_CALL_REL32, 3, 0, 0, 0, BUSTER_WF_MOP_FLAG_RELOC, (int32_t)sym(name)); }
static void call_reg(uint32_t r) { op(WF_MOP_CALL_REG, 3, r, 0, 0, 0, 0); }

// ---------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------

// SHARED: in a COMDAT group of its own, as inline functions and template instances are.
static void begin(const char* name, bool shared, uint32_t frame)
{
    char text[4096];
    const uint32_t group = shared ? group_of(name) : 0;
    snprintf(text, sizeof(text), ".text.%s", name);
    fn = &ob_fns[ob_fn_count++];
    *fn = (ObFn){ .symbol = sym(name), .section = section(text, SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, 16, group), .begin = label(), .end = label(), .calls = ob_call_count, .types = ob_type_count };
    define(name, fn->section, 0, 0, shared ? STB_WEAK : STB_GLOBAL, STT_FUNC);
    place(fn->begin);
    op(WF_MOP_PUSH_R, 3, RBP, 0, 0, 0, 0);
    mov(RBP, RSP);
    op(WF_MOP_SUB_RI, 3, RSP, 0, 0, 0, (int32_t)((frame + 15u) & ~15u));
}

// A thunk: it adjusts `this` and jumps, on its caller's frame.
static void begin_bare(const char* name, bool shared)
{
    char text[4096];
    const uint32_t group = shared ? group_of(name) : 0;
    snprintf(text, sizeof(text), ".text.%s", name);
    fn = &ob_fns[ob_fn_count++];
    *fn = (ObFn){ .symbol = sym(name), .section = section(text, SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, 16, group), .begin = label(), .end = label(), .calls = ob_call_count, .types = ob_type_count,
                  .bare = true };
    define(name, fn->section, 0, 0, shared ? STB_WEAK : STB_GLOBAL, STT_FUNC);
    place(fn->begin);
}

static void jump_to(const char* name)
{
    op(WF_MOP_JMP_REL32, 2, 0, 0, 0, BUSTER_WF_MOP_FLAG_RELOC, (int32_t)sym(name));
}

static void leave(void)
{
    op(WF_MOP_LEAVE_RET, 0, 0, 0, 0, 0, 0);
}

static void end(void)
{
    place(fn->end);
    fn->call_count = ob_call_count - fn->calls;
    fn->type_count = ob_type_count - fn->types;
}

// Calls that may throw, with the landing pad's label. ACTION: 0 for a cleanup.
static uint32_t guard_begin(void)
{
    const uint32_t l = label();
    place(l);
    return l;
}

static void guard_end(uint32_t from, uint32_t pad, uint32_t action)
{
    const uint32_t l = label();
    place(l);
    ob_calls[ob_call_count++] = (ObCall){ from, l, pad, action };
    fn->table = true;
}

static void try_call(const char* name, uint32_t pad, uint32_t action)
{
    const uint32_t from = guard_begin();
    call(name);
    guard_end(from, pad, action);
}

static void try_call_reg(uint32_t r, uint32_t pad, uint32_t action)
{
    const uint32_t from = guard_begin();
    call_reg(r);
    guard_end(from, pad, action);
}

// A type to catch: its number, from 1. NULL catches everything.
static uint32_t catches(const char* type)
{
    ob_types[ob_type_count++] = type != NULL ? sym(type) : 0;
    return ob_type_count - fn->types;
}

// A chain of action records: the filters tried in order, 0 last for a cleanup. Returns what a call names.
static uint32_t actions(uint32_t count, const int8_t* filters)
{
    const uint32_t first = fn->action_size;
    for (uint32_t i = 0; i < count; i += 1)
    {
        fn->actions[fn->action_size++] = (uint8_t)filters[i] & 0x7fu;
        fn->actions[fn->action_size++] = i + 1u < count ? 1u : 0u; // the next record starts one byte behind this field
    }
    return first + 1u;
}

// ---------------------------------------------------------------------------
// Exception tables and unwinding
// ---------------------------------------------------------------------------

static uint32_t uleb(uint8_t* p, uint32_t v)
{
    uint32_t n = 0;
    do
    {
        p[n++] = (uint8_t)((v & 0x7fu) | (v > 0x7fu ? 0x80u : 0u));
        v >>= 7;
    } while (v != 0);
    return n;
}

// A pointer to NAME in a group of its own, for tables that must hold no address of a library's symbol.
static uint32_t indirect(const char* name)
{
    char ref[4096];
    snprintf(ref, sizeof(ref), "DW.ref.%s", name);
    const uint32_t s = sym(ref);
    if (ob_symbols[s].section == 0)
    {
        char text[4200];
        snprintf(text, sizeof(text), ".data.%s", ref);
        const uint32_t data = section(text, SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, 8, group_of(ref));
        put_address(data, name, 0);
        define(ref, data, 0, 8, STB_WEAK, STT_OBJECT);
        ob_symbols[s].visibility = STV_HIDDEN;
    }
    return s;
}

static uint32_t write_table(const ObFn* f)
{
    char name[4200];
    uint8_t text[4096];
    const ObSection* const code = &ob_sections[f->section];
    snprintf(name, sizeof(name), ".gcc_except_table%s", code->name + 5);
    const uint32_t t = section(name, SHT_PROGBITS, SHF_ALLOC, 4, code->group);
    // The call sites, in the order of their bytes. Calls that no pad guards let an exception pass, unless the function is
    // noexcept: a call that the table leaves out ends the program.
    uint32_t n = 0;
    uint32_t covered = 0;
    for (uint32_t i = 0; i <= f->call_count; i += 1)
    {
        const ObCall* const c = i < f->call_count ? &ob_calls[f->calls + i] : NULL;
        const uint32_t next = c != NULL ? c->from : f->end;
        if (next > covered && !f->closed)
        {
            n += uleb(text + n, covered);
            n += uleb(text + n, next - covered);
            n += uleb(text + n, 0);
            n += uleb(text + n, 0);
        }
        if (c != NULL)
        {
            n += uleb(text + n, c->from);
            n += uleb(text + n, c->to - c->from);
            n += uleb(text + n, c->pad);
            n += uleb(text + n, c->action);
            covered = c->to;
        }
    }
    uint8_t head[16];
    uint32_t h = 0;
    uint8_t size[8];
    const uint32_t size_n = uleb(size, n);
    head[h++] = 0xff;                                  // landing pads count from the function's start
    head[h++] = f->type_count != 0 ? 0x9b : 0xff;      // types: indirect, relative, 4 bytes
    if (f->type_count != 0)
    {
        // The distance to the types' end, padded so that they are aligned.
        const uint32_t rest = 1u + size_n + n + f->action_size;
        uint32_t base_n = 1;
        uint32_t pad = 0;
        for (uint32_t round = 0; round < 4u; round += 1)
        {
            pad = (4u - ((h + base_n + rest) & 3u)) & 3u;
            uint8_t scratch[8];
            base_n = uleb(scratch, rest + pad + 4u * f->type_count);
        }
        h += uleb(head + h, rest + pad + 4u * f->type_count);
        put(t, head, h);
        const uint8_t encoding = 0x01; // uleb128 call sites
        put(t, &encoding, 1);
        put(t, size, size_n);
        put(t, text, n);
        put(t, f->actions, f->action_size);
        put(t, NULL, pad);
        // The types backwards: number 1 is the last.
        for (uint32_t i = f->type_count; i > 0; i -= 1)
        {
            const uint32_t type = ob_types[f->types + i - 1u];
            const uint32_t at = put(t, NULL, 4);
            if (type != 0)
            {
                relocate(t, at, indirect(ob_symbols[type].name), 0, R_X86_64_PC32);
            }
        }
    }
    else
    {
        const uint8_t encoding = 0x01;
        put(t, head, h);
        put(t, &encoding, 1);
        put(t, size, size_n);
        put(t, text, n);
        put(t, f->actions, f->action_size);
    }
    return t;
}

static void write_frames(void)
{
    const uint32_t eh = section(".eh_frame", SHT_X86_64_UNWIND, SHF_ALLOC, 8, 0);
    // The engine's own header, and a second one with a personality and exception tables.
    put(eh, wf_eh_cie, BUSTER_WF_EH_CIE_SIZE);
    static const uint8_t cie[32] = {
        0x1c, 0, 0, 0, 0, 0, 0, 0, 1, 'z', 'P', 'L', 'R', 0, 1, 0x78, 0x10, 7, 0x9b, 0, 0, 0, 0, 0x1b, 0x1b, 0x0c, 7, 8, 0x90, 1, 0, 0,
    };
    const uint32_t second = put(eh, cie, 32);
    relocate(eh, second + 19u, indirect("__gxx_personality_v0"), 0, R_X86_64_PC32);
    for (uint32_t i = 0; i < ob_fn_count; i += 1)
    {
        const ObFn* const f = &ob_fns[i];
        const uint32_t table = f->table ? write_table(f) : 0;
        const uint32_t at = ob_sections[eh].size;
        // length, header, start, size, augmentation, then the engine's rows for push rbp; mov rbp, rsp.
        static const uint8_t rows[8] = { 0x42, 0x0e, 0x10, 0x86, 0x02, 0x43, 0x0d, 0x06 };
        uint8_t row[40] = { 0 };
        const uint32_t length = table != 0 ? 28u : 24u;
        const uint32_t header = at + 4u - (table != 0 ? second : 0u);
        const uint32_t size = f->end;
        memcpy(row, &length, 4);
        memcpy(row + 4, &header, 4);
        memcpy(row + 12, &size, 4);
        row[16] = table != 0 ? 4 : 0;
        memcpy(row + (table != 0 ? 21 : 17), rows, f->bare ? 0u : 8u);
        put(eh, row, length + 4u);
        relocate(eh, at + 8u, ob_sections[f->section].symbol, 0, R_X86_64_PC32);
        if (table != 0)
        {
            relocate(eh, at + 17u, ob_sections[table].symbol, 0, R_X86_64_PC32);
        }
    }
}

// ---------------------------------------------------------------------------
// The file
// ---------------------------------------------------------------------------

// Encodes what is emitted and hands each function its bytes and relocations; labels become offsets in the function. The
// encoder's labels start again, as they do for each of the engine's tiles.
static void ob_take(void)
{
    wf_encode_flush(&ob_eng);
    uint8_t* const text = ob_eng.text;
    const uint32_t* const offsets = ob_eng.label_off;
    if (ob_labels >= BUSTER_WF_MAX_LABELS || ob_eng.failed)
    {
        fprintf(stderr, "abi: %s\n", ob_eng.failed ? ob_eng.fail_reason : "too many labels");
        exit(2);
    }
    for (uint32_t i = 0; i < ob_eng.patch_count; i += 1)
    {
        const uint32_t at = ob_eng.patches[i].text_off;
        const int32_t rel = (int32_t)offsets[ob_eng.patches[i].label_id] - (int32_t)(at + 4u);
        memcpy(text + at, &rel, 4);
    }
    uint32_t r = 0;
    for (uint32_t i = ob_taken; i < ob_fn_count; i += 1)
    {
        ObFn* const f = &ob_fns[i];
        const uint32_t from = offsets[f->begin];
        const uint32_t to = offsets[f->end];
        put(f->section, text + from, to - from);
        ob_symbols[f->symbol].size = to - from;
        for (; r < ob_eng.reloc_count && ob_eng.relocs[r].offset < to; r += 1)
        {
            const WfObjReloc* const x = &ob_eng.relocs[r];
            const bool from_got = (x->sym_idx & OB_GOT) != 0;
            relocate(f->section, x->offset - from, x->sym_idx & ~OB_GOT, x->addend, from_got ? R_X86_64_REX_GOTPCRELX : x->type);
        }
        for (uint32_t c = f->calls; c < f->calls + f->call_count; c += 1)
        {
            ob_calls[c].from = offsets[ob_calls[c].from] - from;
            ob_calls[c].to = offsets[ob_calls[c].to] - from;
            ob_calls[c].pad = ob_calls[c].pad != 0 ? offsets[ob_calls[c].pad] - from : 0;
        }
        f->begin = 0;
        f->end = to - from;
    }
    ob_taken = ob_fn_count;
    ob_eng.text_used = 0;
    ob_eng.reloc_count = 0;
    ob_eng.patch_count = 0;
    ob_labels = 1;
}

static void ob_finish(const char* path)
{
    ob_take();
    write_frames();

    // Numbers: the groups first, then each section with its relocations, then the tables.
    uint32_t next = 1;
    for (uint32_t g = 1; g < ob_group_count; g += 1)
    {
        ob_groups[g].index = next++;
    }
    for (uint32_t s = 1; s < ob_section_count; s += 1)
    {
        ob_sections[s].index = next;
        next += ob_sections[s].reloc_count != 0 ? 2u : 1u;
    }
    const uint32_t note = next++; // .note.GNU-stack
    const uint32_t symtab = next++;
    const bool extended = next + 3u >= SHN_LORESERVE;
    const uint32_t shndx = extended ? next++ : 0;
    const uint32_t strtab = next++;
    const uint32_t shstrtab = next++;
    const uint32_t count = next;

    size_t names_cap = 64;
    for (uint32_t i = 1; i < ob_symbol_count; i += 1)
    {
        names_cap += strlen(ob_symbols[i].name) + 1u;
    }
    char* const names = (char*)calloc(1, names_cap);
    uint32_t names_size = 1;
    Elf64_Sym* const table = (Elf64_Sym*)calloc(ob_symbol_count, sizeof(Elf64_Sym));
    uint32_t* const wide = (uint32_t*)calloc(ob_symbol_count, 4u);
    uint32_t n = 1;
    uint32_t locals = 1;
    for (uint32_t pass = 0; pass < 2u; pass += 1)
    {
        for (uint32_t i = 1; i < ob_symbol_count; i += 1)
        {
            ObSymbol* const s = &ob_symbols[i];
            if ((s->bind == STB_LOCAL) == (pass == 0))
            {
                const uint32_t index = s->section != 0 ? ob_sections[s->section].index : 0;
                const size_t len = strlen(s->name);
                table[n] = (Elf64_Sym){ .st_name = len != 0 ? names_size : 0, .st_info = ELF64_ST_INFO(s->bind, s->type), .st_other = s->visibility,
                                        .st_shndx = (uint16_t)(index >= SHN_LORESERVE ? SHN_XINDEX : index), .st_value = s->value, .st_size = s->size };
                wide[n] = index >= SHN_LORESERVE ? index : 0;
                if (len != 0)
                {
                    memcpy(names + names_size, s->name, len + 1u);
                    names_size += (uint32_t)len + 1u;
                }
                s->index = n;
                n += 1;
            }
        }
        locals = pass == 0 ? n : locals;
    }

    size_t shstr_cap = 256;
    for (uint32_t s = 1; s < ob_section_count; s += 1)
    {
        shstr_cap += 2u * strlen(ob_sections[s].name) + 16u;
    }
    char* const shstr = (char*)calloc(1, shstr_cap);
    uint32_t shstr_size = 1;
    Elf64_Shdr* const headers = (Elf64_Shdr*)calloc(count, sizeof(Elf64_Shdr));
    FILE* const file = fopen(path, "wb");
    uint64_t at = sizeof(Elf64_Ehdr);
    Elf64_Ehdr top = {
        .e_ident = { ELFMAG0, ELFMAG1, ELFMAG2, ELFMAG3, ELFCLASS64, ELFDATA2LSB, EV_CURRENT },
        .e_type = ET_REL, .e_machine = EM_X86_64, .e_version = EV_CURRENT, .e_ehsize = sizeof(Elf64_Ehdr), .e_shentsize = sizeof(Elf64_Shdr),
        .e_shnum = (uint16_t)(count >= SHN_LORESERVE ? 0 : count), .e_shstrndx = (uint16_t)(shstrtab >= SHN_LORESERVE ? SHN_XINDEX : shstrtab),
    };
    if (file == NULL)
    {
        perror(path);
        exit(2);
    }
    fwrite(&top, sizeof(top), 1, file);
#define OB_NAME(text) (memcpy(shstr + shstr_size, text, strlen(text) + 1u), shstr_size += (uint32_t)strlen(text) + 1u, shstr_size - (uint32_t)strlen(text) - 1u)
#define OB_WRITE(header, bytes, length) \
    do \
    { \
        const uint64_t a = (header)->sh_addralign > 1u ? (header)->sh_addralign : 1u; \
        static const uint8_t zero[64]; \
        fwrite(zero, 1, (size_t)((a - at % a) % a), file); \
        at += (a - at % a) % a; \
        (header)->sh_offset = at; \
        (header)->sh_size = (length); \
        fwrite((bytes), 1, (size_t)(length), file); \
        at += (length); \
    } while (0)
    const uint32_t group_name = OB_NAME(".group");
    for (uint32_t g = 1; g < ob_group_count; g += 1)
    {
        const ObGroup* const x = &ob_groups[g];
        uint32_t* const words = (uint32_t*)calloc(2u * x->count + 1u, 4u);
        uint32_t w = 0;
        words[w++] = GRP_COMDAT;
        for (uint32_t i = 0; i < x->count; i += 1)
        {
            words[w++] = ob_sections[x->members[i]].index;
            if (ob_sections[x->members[i]].reloc_count != 0)
            {
                words[w++] = ob_sections[x->members[i]].index + 1u;
            }
        }
        Elf64_Shdr* const h = &headers[x->index];
        *h = (Elf64_Shdr){ .sh_name = group_name, .sh_type = SHT_GROUP, .sh_link = symtab, .sh_info = ob_symbols[x->symbol].index, .sh_addralign = 4, .sh_entsize = 4 };
        OB_WRITE(h, words, 4u * w);
        free(words);
    }
    for (uint32_t s = 1; s < ob_section_count; s += 1)
    {
        const ObSection* const x = &ob_sections[s];
        Elf64_Shdr* const h = &headers[x->index];
        *h = (Elf64_Shdr){ .sh_name = OB_NAME(x->name), .sh_type = x->type, .sh_flags = x->flags, .sh_addralign = x->align };
        if (x->type == SHT_NOBITS)
        {
            h->sh_offset = at;
            h->sh_size = x->size;
        }
        else
        {
            OB_WRITE(h, x->data, x->size);
        }
        if (x->reloc_count != 0)
        {
            Elf64_Rela* const rows = (Elf64_Rela*)calloc(x->reloc_count, sizeof(Elf64_Rela));
            for (uint32_t i = 0; i < x->reloc_count; i += 1)
            {
                rows[i] = (Elf64_Rela){ .r_offset = x->relocs[i].offset, .r_info = ELF64_R_INFO((uint64_t)ob_symbols[x->relocs[i].symbol].index, x->relocs[i].type), .r_addend = x->relocs[i].addend };
            }
            char rela[4300];
            snprintf(rela, sizeof(rela), ".rela%s", x->name);
            Elf64_Shdr* const rh = &headers[x->index + 1u];
            *rh = (Elf64_Shdr){ .sh_name = OB_NAME(rela), .sh_type = SHT_RELA, .sh_flags = SHF_INFO_LINK | (x->group != 0 ? SHF_GROUP : 0u), .sh_link = symtab, .sh_info = x->index,
                                .sh_addralign = 8, .sh_entsize = sizeof(Elf64_Rela) };
            OB_WRITE(rh, rows, sizeof(Elf64_Rela) * (uint64_t)x->reloc_count);
            free(rows);
        }
    }
    headers[note] = (Elf64_Shdr){ .sh_name = OB_NAME(".note.GNU-stack"), .sh_type = SHT_PROGBITS, .sh_offset = at, .sh_addralign = 1 };
    headers[symtab] = (Elf64_Shdr){ .sh_name = OB_NAME(".symtab"), .sh_type = SHT_SYMTAB, .sh_link = strtab, .sh_info = locals, .sh_addralign = 8, .sh_entsize = sizeof(Elf64_Sym) };
    OB_WRITE(&headers[symtab], table, sizeof(Elf64_Sym) * (uint64_t)n);
    if (extended)
    {
        headers[shndx] = (Elf64_Shdr){ .sh_name = OB_NAME(".symtab_shndx"), .sh_type = SHT_SYMTAB_SHNDX, .sh_link = symtab, .sh_addralign = 4, .sh_entsize = 4 };
        OB_WRITE(&headers[shndx], wide, 4u * (uint64_t)n);
    }
    headers[strtab] = (Elf64_Shdr){ .sh_name = OB_NAME(".strtab"), .sh_type = SHT_STRTAB, .sh_addralign = 1 };
    OB_WRITE(&headers[strtab], names, names_size);
    headers[shstrtab] = (Elf64_Shdr){ .sh_name = OB_NAME(".shstrtab"), .sh_type = SHT_STRTAB, .sh_addralign = 1 };
    OB_WRITE(&headers[shstrtab], shstr, shstr_size);
    headers[0].sh_size = count >= SHN_LORESERVE ? count : 0;
    headers[0].sh_link = shstrtab >= SHN_LORESERVE ? shstrtab : 0;
    static const uint8_t zero[8];
    fwrite(zero, 1, (size_t)((8u - at % 8u) % 8u), file);
    at += (8u - at % 8u) % 8u;
    top.e_shoff = at;
    fwrite(headers, sizeof(Elf64_Shdr), count, file);
    fseek(file, 0, SEEK_SET);
    fwrite(&top, sizeof(top), 1, file);
    fclose(file);
    fprintf(stderr, "%s: %u sections, %u symbols, %u groups, %u functions\n", path, count, n, ob_group_count - 1u, ob_fn_count);
}
#endif
