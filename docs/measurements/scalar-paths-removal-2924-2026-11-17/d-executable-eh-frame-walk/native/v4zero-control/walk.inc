typedef uint32_t NameId;
typedef uint32_t AtomId;
typedef uint32_t SymbolId;
typedef uint32_t FixupId;
typedef struct Arena Arena;
typedef struct String8 String8;
typedef unsigned int LinkError;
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

#define BUSTER_LINK_FIXUP_PC32 5
#define BUSTER_LINK_FIXUP_KIND 0x7f
#define BUSTER_LINK_FIXUP_WIDE 0x80
#define BUSTER_EXECUTABLE_EH_PE_PCREL_SDATA4 0x1b
#define BUSTER_EXECUTABLE_EH_FRAME_CIES 8
static uint32_t executable_load32(const uint8_t* bytes)
{
    uint32_t result;
    memcpy(&result, bytes, sizeof(result));
    return result;
}
static bool executable_leb128(const uint8_t* bytes, uint64_t end, uint64_t* position, uint64_t* value)
{
    uint64_t at = *position;
    uint64_t result = 0;
    uint32_t shift = 0;
    bool more = true;
    while (more && at < end)
    {
        result |= shift < 64 ? (uint64_t)(bytes[at] & 0x7f) << shift : 0;
        more = (bytes[at] & 0x80) != 0;
        shift += 7;
        at += 1;
    }
    *position = at;
    if (value != 0)
    {
        *value = result;
    }
    return !more;
}
static uint32_t executable_pointer_bytes(uint8_t encoding)
{
    static const uint32_t bytes[16] = { 8, 0, 2, 4, 8, UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX, 0, 2, 4, 8, UINT32_MAX, UINT32_MAX, UINT32_MAX };
    return bytes[encoding & 0x0f];
}
static bool executable_cie_indexable(const uint8_t* bytes, uint64_t cie, uint32_t length)
{
    const uint64_t end = cie + 4 + (uint64_t)length;
    uint64_t position = cie + 8;
    const uint8_t version = position < end ? bytes[position] : 0;
    position += 1;
    const uint64_t augmentation = position;
    while (position < end && bytes[position] != 0)
    {
        position += 1;
    }
    bool valid = (version == 1 || version == 3) && position < end && bytes[augmentation] == 'z';
    position += 1;
    // The code and data alignments, and the return address register: a byte in version 1, a LEB128 in 3.
    valid = valid && executable_leb128(bytes, end, &position, 0) && executable_leb128(bytes, end, &position, 0);
    valid = valid && (version == 3 ? executable_leb128(bytes, end, &position, 0) : position < end);
    position += version == 1 ? 1 : 0;
    uint64_t data_length = 0;
    valid = valid && executable_leb128(bytes, end, &position, &data_length) && data_length <= end - position;
    const uint64_t data_end = valid ? position + data_length : 0;
    bool encoded = false;
    for (uint64_t a = augmentation + 1; valid && bytes[a] != 0; a += 1)
    {
        const uint8_t letter = bytes[a];
        const uint8_t datum = position < data_end ? bytes[position] : 0;
        const uint32_t pointer = letter == 'P' ? executable_pointer_bytes(datum) : 0;
        valid = (letter == 'S' || position < data_end) && (letter == 'R' || letter == 'P' || letter == 'L' || letter == 'S') && pointer != UINT32_MAX;
        encoded = encoded || (letter == 'R' && datum == BUSTER_EXECUTABLE_EH_PE_PCREL_SDATA4);
        valid = valid && (letter != 'R' || datum == BUSTER_EXECUTABLE_EH_PE_PCREL_SDATA4);
        position += letter == 'S' ? 0 : 1;
        if (valid && letter == 'P' && pointer == 0)
        {
            valid = executable_leb128(bytes, data_end, &position, 0);
        }
        position += letter == 'P' ? pointer : 0;
    }
    return valid && encoded && position <= data_end;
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
static __attribute__((noinline)) uint32_t executable_eh_frame_walk_base(const Link* link, AtomId atom, int32_t* entries, uint64_t header, uint64_t address)
{
    const uint8_t* bytes = link->atoms.bytes[atom];
    const uint64_t size = link->atoms.size[atom];
    const LinkFixups* fixups = &link->fixups;
    FixupId fixup = link->atoms.fixup_begin[atom];
    const FixupId fixups_end = fixup + link->atoms.fixup_count[atom];
    uint64_t cies[BUSTER_EXECUTABLE_EH_FRAME_CIES];
    uint32_t cie_count = 0;
    uint64_t offset = 0;
    uint32_t count = 0;
    bool valid = bytes != 0 || size == 0;
    bool ended = false;
    while (valid && !ended && offset < size)
    {
        valid = size - offset >= 4;
        const uint32_t length = valid ? executable_load32(bytes + offset) : 0;
        ended = valid && length == 0;
        valid = valid && (ended || (length >= 4 && (uint64_t)length <= size - offset - 4));
        const uint32_t id = valid && !ended ? executable_load32(bytes + offset + 4) : 0;
        if (valid && !ended && id == 0)
        {
            valid = cie_count < BUSTER_EXECUTABLE_EH_FRAME_CIES && executable_cie_indexable(bytes, offset, length);
            cies[valid ? cie_count : 0] = offset;
            cie_count += valid ? 1 : 0;
        }
        else if (valid && !ended)
        {
            // Its CIE, from its pointer's field, among the ones met; and its pc_begin's fixup, the fixups being in
            // offset order.
            const uint64_t pointed = offset + 4 >= id ? offset + 4 - id : UINT64_MAX;
            bool known = false;
            for (uint32_t c = 0; c < cie_count; c += 1)
            {
                known = known || cies[c] == pointed;
            }
            while (fixup < fixups_end && fixups->offset[fixup] < offset + 8)
            {
                fixup += 1;
            }
            valid = known && length >= 12 && fixup < fixups_end && fixups->offset[fixup] == offset + 8 &&
                    (fixups->kind[fixup] & BUSTER_LINK_FIXUP_KIND) == BUSTER_LINK_FIXUP_PC32;
            if (valid && entries != 0)
            {
                // The function's address, S + A, from the header, which must fit the entry.
                const int64_t reference = link->symbols.reference[fixups->target[fixup]];
                int64_t initial = 0;
                valid = !__builtin_add_overflow(reference - (int64_t)header, link_fixup_addend(link, fixup), &initial) && initial >= INT32_MIN && initial <= INT32_MAX;
                entries[2 * (uint64_t)count] = (int32_t)initial;
                entries[2 * (uint64_t)count + 1] = (int32_t)(address + offset - header);
            }
            count += valid ? 1 : 0;
        }
        offset += valid && !ended ? 4 + (uint64_t)length : 0;
    }
    return valid ? count : UINT32_MAX;
}
static __attribute__((noinline)) uint32_t executable_eh_frame_walk_head(const Link* link, AtomId atom, int32_t* restrict entries, uint64_t header, uint64_t address)
{
    const uint8_t* bytes = link->atoms.bytes[atom];
    const uint64_t size = link->atoms.size[atom];
    const LinkFixups* fixups = &link->fixups;
    const uint32_t* fixup_offsets = fixups->offset;
    const uint8_t* fixup_kinds = fixups->kind;
    FixupId fixup = link->atoms.fixup_begin[atom];
    const FixupId fixups_end = fixup + link->atoms.fixup_count[atom];
    __m512i cies = _mm512_setzero_si512();
    uint32_t next_cie = 1;
    uint64_t offset = 0;
    uint32_t count = 0;
    bool valid = bytes != 0 || size == 0;
    while (valid && size - offset >= 8)
    {
        uint64_t head;
        memcpy(&head, bytes + offset, sizeof(head));
        const uint32_t length = (uint32_t)head;
        const uint32_t id = (uint32_t)(head >> 32);
        if (length == 0)
        {
            offset = size;
        }
        else if (length < 4 || (uint64_t)length > size - offset - 4)
        {
            valid = false;
        }
        else
        {
            if (id == 0)
            {
                valid = next_cie < (1u << BUSTER_EXECUTABLE_EH_FRAME_CIES) && executable_cie_indexable(bytes, offset, length);
                cies = _mm512_mask_set1_epi64(cies, (__mmask8)next_cie, (int64_t)offset);
                next_cie <<= 1;
            }
            else
            {
                // Only lanes set by an earlier CIE can match the pointer. An underflow cannot match a preceding offset.
                const __mmask8 known_cies = (__mmask8)(next_cie - 1);
                const __m512i pointed = _mm512_set1_epi64((int64_t)(offset + 4 - id));
                const bool known = _mm512_mask_cmpeq_epi64_mask(known_cies, cies, pointed) != 0;
                const uint64_t field = offset + 8;
                while (fixup < fixups_end && fixup_offsets[fixup] < field)
                {
                    fixup += 1;
                }
                valid = known && length >= 12 && fixup < fixups_end && fixup_offsets[fixup] == field && (fixup_kinds[fixup] & BUSTER_LINK_FIXUP_KIND) == BUSTER_LINK_FIXUP_PC32;
                if (valid && entries != 0)
                {
                    const int64_t reference = link->symbols.reference[fixups->target[fixup]];
                    int64_t initial = 0;
                    valid = !__builtin_add_overflow(reference - (int64_t)header, link_fixup_addend(link, fixup), &initial) && initial >= INT32_MIN && initial <= INT32_MAX;
                    const uint64_t entry = ((uint64_t)(uint32_t)(address + offset - header) << 32) | (uint32_t)initial;
                    memcpy(entries, &entry, sizeof(entry));
                    entries += 2;
                }
                count += 1;
                fixup += 1;
            }
            offset += 4 + (uint64_t)length;
        }
    }
    // The short tail can contain only a zero-length terminator, which needs no CIE pointer.
    valid = valid && (offset == size || (size - offset >= 4 && executable_load32(bytes + offset) == 0));
    return valid ? count : UINT32_MAX;
}
