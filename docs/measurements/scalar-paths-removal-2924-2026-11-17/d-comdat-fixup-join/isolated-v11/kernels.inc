// Extracted from buster src/buster/compiler/{link,bind}.c. Compare exact production kernels.
#include <stdbool.h>
#include <stdint.h>
#include <immintrin.h>
typedef struct Arena Arena;
typedef struct String8 { const char* pointer; uint64_t length; } String8;
typedef uint32_t NameId;
typedef uint32_t AtomId;
typedef uint32_t SymbolId;
typedef uint32_t FixupId;

#define BUSTER_LINK_FIXUP_NONE 0
#define BUSTER_LINK_FIXUP_CALL 1
#define BUSTER_LINK_FIXUP_CALL_GOT 2
#define BUSTER_LINK_FIXUP_LOAD_GOT 3
#define BUSTER_LINK_FIXUP_GOTPCREL 4
#define BUSTER_LINK_FIXUP_PC32 5
#define BUSTER_LINK_FIXUP_TPOFF32 6
#define BUSTER_LINK_FIXUP_GOTTPOFF 7
#define BUSTER_LINK_FIXUP_ABS64 8
#define BUSTER_LINK_FIXUP_PC64 9
#define BUSTER_LINK_FIXUP_ABS32 10
#define BUSTER_LINK_FIXUP_ABS32S 11
#define BUSTER_LINK_FIXUP_SIZE32 12
#define BUSTER_LINK_FIXUP_SIZE64 13
#define BUSTER_LINK_FIXUP_TLSGD 14
#define BUSTER_LINK_FIXUP_TLSLD 15
#define BUSTER_LINK_FIXUP_DTPOFF32 16
#define BUSTER_LINK_FIXUP_TPOFF64 17
#define BUSTER_LINK_FIXUP_DTPOFF64 18
#define BUSTER_LINK_FIXUP_KINDS 19
// A fixup's kind is its BUSTER_LINK_FIXUP_KIND bits, and BUSTER_LINK_FIXUP_WIDE says its addend is in the side table.
#define BUSTER_LINK_FIXUP_KIND 0x7f
#define BUSTER_LINK_FIXUP_WIDE 0x80

// The fields of an instruction a fixup can patch, as link_instruction_field classifies them: a branch's rel32, a
// RIP-relative displacement, any other 32-bit displacement or a 32-bit immediate, and a 64-bit immediate or address.
// Fields of 8 and 16 bits, and displacements that aren't 32-bit, are none of these.
typedef enum LinkField
{
    LINK_FIELD_NONE,
    LINK_FIELD_BRANCH32,
    LINK_FIELD_RIP32,
    LINK_FIELD_ABSOLUTE32,
    LINK_FIELD_ABSOLUTE64,
} LinkField;

// What a kind is: its name (for diagnostics), its field's width, whether its value is measured from the field (so that
// an instruction's addend loses the distance to its end), and the instruction fields it can patch (a bit per LinkField;
// none for PC64, which is only data). The table's rows are the kinds.
typedef struct LinkFixupKind LinkFixupKind;
struct LinkFixupKind
{
    const char* name;
    uint8_t width;
    bool pc_relative;
    uint8_t fields;
};

#define BUSTER_LINK_FIELD_BIT(field) (1u << (field))
#define BUSTER_LINK_FIELDS_BRANCH (BUSTER_LINK_FIELD_BIT(LINK_FIELD_BRANCH32))
#define BUSTER_LINK_FIELDS_RIP (BUSTER_LINK_FIELD_BIT(LINK_FIELD_RIP32))
#define BUSTER_LINK_FIELDS_ABSOLUTE32 (BUSTER_LINK_FIELD_BIT(LINK_FIELD_ABSOLUTE32))
#define BUSTER_LINK_FIELDS_ABSOLUTE64 (BUSTER_LINK_FIELD_BIT(LINK_FIELD_ABSOLUTE64))

static const LinkFixupKind link_fixup_kinds[BUSTER_LINK_FIXUP_KINDS] = {
    [BUSTER_LINK_FIXUP_NONE] = {
        .name = "none",
        .width = 0,
        .pc_relative = false,
        .fields = 0,
    },
    [BUSTER_LINK_FIXUP_CALL] = {
        .name = "call",
        .width = 4,
        .pc_relative = true,
        .fields = BUSTER_LINK_FIELDS_BRANCH,
    },
    [BUSTER_LINK_FIXUP_CALL_GOT] = {
        .name = "call_got",
        .width = 4,
        .pc_relative = true,
        .fields = BUSTER_LINK_FIELDS_RIP,
    },
    [BUSTER_LINK_FIXUP_LOAD_GOT] = {
        .name = "load_got",
        .width = 4,
        .pc_relative = true,
        .fields = BUSTER_LINK_FIELDS_RIP,
    },
    [BUSTER_LINK_FIXUP_GOTPCREL] = {
        .name = "gotpcrel",
        .width = 4,
        .pc_relative = true,
        .fields = BUSTER_LINK_FIELDS_RIP,
    },
    [BUSTER_LINK_FIXUP_PC32] = {
        .name = "pc32",
        .width = 4,
        .pc_relative = true,
        .fields = BUSTER_LINK_FIELDS_BRANCH | BUSTER_LINK_FIELDS_RIP,
    },
    [BUSTER_LINK_FIXUP_TPOFF32] = {
        .name = "tpoff32",
        .width = 4,
        .pc_relative = false,
        .fields = BUSTER_LINK_FIELDS_ABSOLUTE32,
    },
    [BUSTER_LINK_FIXUP_GOTTPOFF] = {
        .name = "gottpoff",
        .width = 4,
        .pc_relative = true,
        .fields = BUSTER_LINK_FIELDS_RIP,
    },
    [BUSTER_LINK_FIXUP_ABS64] = {
        .name = "abs64",
        .width = 8,
        .pc_relative = false,
        .fields = BUSTER_LINK_FIELDS_ABSOLUTE64,
    },
    [BUSTER_LINK_FIXUP_PC64] = {
        .name = "pc64",
        .width = 8,
        .pc_relative = true,
        .fields = 0,
    },
    [BUSTER_LINK_FIXUP_ABS32] = {
        .name = "abs32",
        .width = 4,
        .pc_relative = false,
        .fields = BUSTER_LINK_FIELDS_ABSOLUTE32,
    },
    [BUSTER_LINK_FIXUP_ABS32S] = {
        .name = "abs32s",
        .width = 4,
        .pc_relative = false,
        .fields = BUSTER_LINK_FIELDS_ABSOLUTE32,
    },
    [BUSTER_LINK_FIXUP_SIZE32] = {
        .name = "size32",
        .width = 4,
        .pc_relative = false,
        .fields = BUSTER_LINK_FIELDS_ABSOLUTE32,
    },
    [BUSTER_LINK_FIXUP_SIZE64] = {
        .name = "size64",
        .width = 8,
        .pc_relative = false,
        .fields = BUSTER_LINK_FIELDS_ABSOLUTE64,
    },
    [BUSTER_LINK_FIXUP_TLSGD] = {
        .name = "tlsgd",
        .width = 4,
        .pc_relative = true,
        .fields = BUSTER_LINK_FIELDS_RIP,
    },
    [BUSTER_LINK_FIXUP_TLSLD] = {
        .name = "tlsld",
        .width = 4,
        .pc_relative = true,
        .fields = BUSTER_LINK_FIELDS_RIP,
    },
    [BUSTER_LINK_FIXUP_DTPOFF32] = {
        .name = "dtpoff32",
        .width = 4,
        .pc_relative = false,
        .fields = BUSTER_LINK_FIELDS_ABSOLUTE32,
    },
    [BUSTER_LINK_FIXUP_TPOFF64] = {
        .name = "tpoff64",
        .width = 8,
        .pc_relative = false,
        .fields = BUSTER_LINK_FIELDS_ABSOLUTE64,
    },
    [BUSTER_LINK_FIXUP_DTPOFF64] = {
        .name = "dtpoff64",
        .width = 8,
        .pc_relative = false,
        .fields = BUSTER_LINK_FIELDS_ABSOLUTE64,
    },
};

typedef enum LinkError
{
    LINK_ERROR_NONE,
    // A table is at its capacity, the name arena can't hold a name, or the arena can't hold the tables.
    LINK_ERROR_FULL,
    // A record names an id that doesn't exist, or 0 where it needs one.
    LINK_ERROR_ID,
    // A record breaks one of the rules above: a class, alignment, size or bytes an atom can't have, flags or a source
    // that don't exist, a symbol outside its atom, defined twice or absolute in an atom, a fixup out of order,
    // overlapping another or outside its atom, a kind that doesn't exist, or a priority out of order, too high or for an
    // atom that isn't an init or fini array's.
    LINK_ERROR_RECORD,
    // A code fixup's field isn't one its kind can patch, or the references don't match the marked instructions.
    LINK_ERROR_FIELD,
    // link_check: a program symbol without an atom, a TLS kind whose target isn't a TLS symbol or another kind whose
    // target is one, a local symbol referred to from another unit, or a shared library's symbol referred to by a kind
    // that can't reach it.
    LINK_ERROR_BINDING,
} LinkError;

// The tables. Each column has room for `capacity` records, record 0 among them, of which `count` are in use.
typedef struct LinkNames LinkNames;
struct LinkNames
{
    const uint8_t** bytes;
    uint32_t* length;
    uint64_t* hash;
    uint32_t count;
    uint32_t capacity;
};

typedef struct LinkAtoms LinkAtoms;
struct LinkAtoms
{
    uint8_t* class;
    uint8_t* alignment_log2;
    uint32_t* unit;
    uint64_t* size;
    // The input section the atom came from (an object's section name, or the name check_program_sections gave its
    // definition), or none for its class's: what a __start_ or __stop_ reference bounds (link_bound_suffix).
    String8* section;
    // Mutable, so that an executable's chunks can be patched where they are.
    uint8_t** bytes;
    // The atom's fixups: fixup_count of them from fixup_begin, or none (both 0).
    FixupId* fixup_begin;
    uint32_t* fixup_count;
    // After layout: an image offset for a loaded atom, a file offset otherwise.
    uint64_t* address;
    uint32_t count;
    uint32_t capacity;
};

typedef struct LinkSymbols LinkSymbols;
struct LinkSymbols
{
    NameId* name;
    AtomId* atom;
    uint64_t* value;
    uint64_t* size;
    uint8_t* flags;
    uint8_t* source;
    // The linker's: 0 until it assigns them.
    uint32_t* got_slot;
    uint32_t* dynamic_index;
    uint16_t* version;
    // After layout: what code that refers to the symbol uses (its address, its GOT slot's for an import, its offset in
    // the TLS block for a TLS variable).
    uint32_t* reference;
    uint32_t count;
    uint32_t capacity;
};

typedef struct LinkFixups LinkFixups;
struct LinkFixups
{
    uint32_t* offset;
    SymbolId* target;
    // Relative to the field, or with BUSTER_LINK_FIXUP_WIDE, the index of the addend in wide_addends.
    int32_t* addend;
    uint8_t* kind;
    uint32_t count;
    uint32_t capacity;
    // The side table, with room for wide_capacity addends, entry 0 among them, of which wide_count are in use.
    int64_t* wide_addends;
    uint32_t wide_count;
    uint32_t wide_capacity;
};

// The init and fini array atoms that have a priority (an object's .init_array.N and .fini_array.N, N from 0 to
// 65535), by atom in id order, entry 0 among them unused: the executable places them before those without one, in the
// order of their priorities and then of their ids, as GNU ld's and lld's SORT_BY_INIT_PRIORITY lay them out.
typedef struct LinkPriorities LinkPriorities;
struct LinkPriorities
{
    AtomId* atom;
    uint16_t* priority;
    uint32_t count;
    uint32_t capacity;
};

// Optional immutable section groups, published after the producer has built its atoms and symbols. Group 0 and
// atom_groups[0] are null. Every other group belongs to one unit, and its atoms share its COMDAT selection. An absent
// signature symbol (signature == 0 and signature_atom == 0) asks the object writer for a local NOTYPE symbol in
// the group's own section. Otherwise signature is an ordinary Link symbol, or signature_atom identifies the section
// whose STT_SECTION symbol is the signature. At most one of the two can be nonzero.
#define BUSTER_LINK_GROUP_COMDAT 1u

typedef struct LinkGroup LinkGroup;
struct LinkGroup
{
    NameId name;
    SymbolId signature;
    AtomId signature_atom;
    uint32_t unit;
    uint32_t flags;
};

typedef struct LinkGroups LinkGroups;
struct LinkGroups
{
    const LinkGroup* data;
    const uint32_t* atom_groups;
    uint32_t count;
    uint32_t atom_count;
};

typedef struct Link Link;
struct Link
{
    LinkNames names;
    LinkAtoms atoms;
    LinkSymbols symbols;
    LinkFixups fixups;
    LinkPriorities priorities;
    LinkGroups groups;
    // Where link_add_name copies names' bytes.
    Arena* name_arena;
    // The first failure, or LINK_ERROR_NONE.
    LinkError error;
    // Set when an atom receives a nonempty section name. It may stay set after a rollback or a discarded group.
    bool has_section_names;
};

static void link_fail(Link* link, LinkError error)
{
    if (link->error == LINK_ERROR_NONE)
    {
        link->error = error;
    }
}

static bool link_fixup_follows(const Link* link, AtomId atom, uint32_t offset, uint8_t kind)
{
    const LinkAtoms* atoms = &link->atoms;
    const uint32_t count = atoms->fixup_count[atom];
    bool result = kind != BUSTER_LINK_FIXUP_NONE && kind < BUSTER_LINK_FIXUP_KINDS && atoms->bytes[atom] != 0;
    if (result)
    {
        result = (uint64_t)offset + link_fixup_kinds[kind].width <= atoms->size[atom];
    }
    if (result && count != 0)
    {
        const FixupId last = atoms->fixup_begin[atom] + count - 1;
        const uint8_t last_kind = link->fixups.kind[last] & BUSTER_LINK_FIXUP_KIND;
        result = last + 1 == link->fixups.count && (uint64_t)link->fixups.offset[last] + link_fixup_kinds[last_kind].width <= offset;
    }
    return result;
}

static FixupId link_add_fixup(Link* link, AtomId atom, uint32_t offset, uint8_t kind, SymbolId target, int64_t addend)
{
    LinkFixups* fixups = &link->fixups;
    const bool wide = addend < INT32_MIN || addend > INT32_MAX;
    FixupId result = 0;
    if (fixups->count == fixups->capacity || (wide && fixups->wide_count == fixups->wide_capacity))
    {
        link_fail(link, LINK_ERROR_FULL);
    }
    else if (atom == 0 || atom >= link->atoms.count || target == 0 || target >= link->symbols.count)
    {
        link_fail(link, LINK_ERROR_ID);
    }
    else if (!link_fixup_follows(link, atom, offset, kind))
    {
        link_fail(link, LINK_ERROR_RECORD);
    }
    else
    {
        result = fixups->count;
        fixups->offset[result] = offset;
        fixups->target[result] = target;
        fixups->kind[result] = kind;
        fixups->addend[result] = (int32_t)addend;
        if (wide)
        {
            // The index, as the column's 32 bits.
            fixups->kind[result] = kind | BUSTER_LINK_FIXUP_WIDE;
            fixups->addend[result] = (int32_t)fixups->wide_count;
            fixups->wide_addends[fixups->wide_count] = addend;
            fixups->wide_count += 1;
        }
        if (link->atoms.fixup_count[atom] == 0)
        {
            link->atoms.fixup_begin[atom] = result;
        }
        link->atoms.fixup_count[atom] += 1;
        fixups->count += 1;
    }
    return result;
}

static int64_t link_fixup_addend(const Link* link, FixupId fixup)
{
    const int32_t addend = link->fixups.addend[fixup];
    int64_t result = addend;
    if ((link->fixups.kind[fixup] & BUSTER_LINK_FIXUP_WIDE) != 0)
    {
        result = link->fixups.wide_addends[(uint32_t)addend];
    }
    return result;
}

#define BUSTER_BIND_BATCH 8

static uint32_t bind_lane_mask(uint32_t count)
{
    return _bzhi_u32(0xff, count);
}

static bool bind_join_record_fixups(Link* link, const LinkFixups* source, AtomId atom, FixupId begin, uint32_t count, SymbolId symbol_begin, const SymbolId* symbols)
{
    LinkFixups* fixups = &link->fixups;
    const FixupId fixup_begin = fixups->count;
    const SymbolId* source_targets = source->target;
    SymbolId* targets_out = fixups->target;
    uint32_t kept_count = 0;
    for (; kept_count < count; kept_count += 1)
    {
        const SymbolId target = symbols[source_targets[begin + kept_count] - symbol_begin];
        if (target == 0)
        {
            break;
        }
        targets_out[fixup_begin + kept_count] = target;
    }
    if (kept_count != 0)
    {
        const uint32_t* source_offsets = source->offset;
        const int32_t* source_addends = source->addend;
        const uint8_t* source_kinds = source->kind;
        const int64_t* source_wide = source->wide_addends;
        uint32_t* offsets = fixups->offset;
        int32_t* addends_out = fixups->addend;
        uint8_t* kinds_out = fixups->kind;
        int64_t* wide_out = fixups->wide_addends;
        FixupId placed = fixup_begin;
        uint32_t wide_count = fixups->wide_count;
        for (uint32_t i = 0; i < kept_count;)
        {
            const FixupId first = begin + i;
            const uint32_t remaining = kept_count - i;
            const uint32_t fixed = remaining < BUSTER_BIND_BATCH ? remaining : BUSTER_BIND_BATCH;
            const __mmask8 kept = (__mmask8)bind_lane_mask(fixed);
            const __m128i kinds = _mm_maskz_loadu_epi8(kept, source_kinds + first);
            const __mmask8 wide = (__mmask8)_mm_movepi8_mask(kinds);
            __m256i addends = _mm256_maskz_loadu_epi32(kept, source_addends + first);
            if (wide != 0)
            {
                const uint32_t count_wide = (uint32_t)__builtin_popcount(wide);
                const uint32_t first_wide = (uint32_t)source_addends[first + _tzcnt_u32(wide)];
                const __m256i lanes8 = _mm256_set_epi32(7, 6, 5, 4, 3, 2, 1, 0);
                const __m256i expected = _mm256_maskz_expand_epi32(wide, _mm256_add_epi32(_mm256_set1_epi32((int32_t)first_wide), lanes8));
                if (count_wide == 1 || _mm256_mask_cmpneq_epi32_mask(wide, expected, addends) == 0)
                {
                    const __mmask8 copied = (__mmask8)bind_lane_mask(count_wide);
                    const __m512i values = _mm512_maskz_loadu_epi64(copied, source_wide + first_wide);
                    _mm512_mask_storeu_epi64(wide_out + wide_count, copied, values);
                    const __m256i delta = _mm256_set1_epi32((int32_t)(wide_count - first_wide));
                    addends = _mm256_mask_add_epi32(addends, wide, addends, delta);
                }
                else
                {
                    const __m512i values = _mm512_mask_i64gather_epi64(_mm512_setzero_si512(), wide, _mm512_cvtepu32_epi64(addends), source_wide, 8);
                    _mm512_mask_compressstoreu_epi64(wide_out + wide_count, wide, values);
                    addends = _mm256_mask_expand_epi32(addends, wide, _mm256_add_epi32(_mm256_set1_epi32((int32_t)wide_count), lanes8));
                }
                wide_count += count_wide;
            }
            _mm256_mask_storeu_epi32(offsets + placed, kept, _mm256_maskz_loadu_epi32(kept, source_offsets + first));
            _mm256_mask_storeu_epi32(addends_out + placed, kept, addends);
            _mm_mask_storeu_epi8(kinds_out + placed, kept, kinds);
            placed += fixed;
            i += fixed;
        }
        link->atoms.fixup_begin[atom] = fixup_begin;
        link->atoms.fixup_count[atom] = placed - fixup_begin;
        fixups->count = placed;
        fixups->wide_count = wide_count;
    }
    return kept_count == count;
}

