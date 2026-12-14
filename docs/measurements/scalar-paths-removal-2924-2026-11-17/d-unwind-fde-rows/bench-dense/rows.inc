#define BUSTER_EMISSION_X86_RSP 7u
#define BUSTER_EMISSION_X86_DWARF_REGISTERS 126u
typedef enum EmissionFrameKind
{
    EMISSION_FRAME_CFA,
    EMISSION_FRAME_CFA_OFFSET,
    EMISSION_FRAME_OFFSET,
    EMISSION_FRAME_REGISTER,
    EMISSION_FRAME_RESTORE,
    EMISSION_FRAME_SAME_VALUE,
    EMISSION_FRAME_UNDEFINED,
    EMISSION_FRAME_REMEMBER_STATE,
    EMISSION_FRAME_RESTORE_STATE,
} EmissionFrameKind;
typedef struct EmissionFrameRow EmissionFrameRow;
// Keep the resolved row padding-free: fixed-shape recognition compares complete rows.
struct EmissionFrameRow
{
    uint32_t offset;
    uint16_t reg;
    uint8_t kind;
    uint8_t reserved;
    int64_t value;
};
#define BUSTER_UNWIND_EVENTS 14
#define BUSTER_UNWIND_ROWS 2
#define BUSTER_UNWIND_ROW_STATES 16
typedef struct UnwindFunction UnwindFunction;
struct UnwindFunction
{
    uint32_t size;
    uint32_t frame_size;
    uint32_t offsets[BUSTER_UNWIND_EVENTS];
    uint8_t saved;
    uint8_t event_count;
    uint8_t pointer;
    uint8_t open;
    uint32_t tail_count;
    const uint32_t* tails;
    const EmissionFrameRow* rows;
    uint32_t row_count;
    uint32_t row_reserved;
};
typedef struct UnwindWriter UnwindWriter;
struct UnwindWriter
{
    uint8_t* bytes;
    uint64_t size;
};
static void unwind_integer(UnwindWriter* writer, uint32_t value, uint32_t bytes)
{
    if (writer->bytes != 0)
    {
        memcpy(writer->bytes + writer->size, &value, bytes);
    }
    writer->size += bytes;
}
static void unwind_uleb(UnwindWriter* writer, uint64_t value)
{
    do
    {
        const uint32_t byte = (uint32_t)(value & 0x7f) | (value > 0x7f ? 0x80 : 0);
        unwind_integer(writer, byte, 1);
        value >>= 7;
    } while (value != 0);
}
static uint32_t unwind_advance_size(uint32_t delta)
{
    return 1 + (delta >= 64) + (delta >= 256) + 2 * (delta >= 65536);
}
static void unwind_advance(UnwindWriter* writer, uint32_t offset, uint32_t* previous)
{
    const uint32_t delta = offset - *previous;
    if (delta < 64)
    {
        unwind_integer(writer, 0x40 | delta, 1); // DW_CFA_advance_loc
    }
    else
    {
        const uint32_t width = unwind_advance_size(delta) - 1;
        const uint32_t opcode = delta < 256 ? 2 : delta < 65536 ? 3 : 4;
        unwind_integer(writer, opcode, 1); // DW_CFA_advance_loc1, DW_CFA_advance_loc2 or DW_CFA_advance_loc4
        unwind_integer(writer, delta, width);
    }
    *previous = offset;
}
static void unwind_sleb(UnwindWriter* writer, int64_t value)
{
    bool more = true;
    while (more)
    {
        const uint32_t byte = (uint32_t)(value & 0x7f);
        value >>= 7;
        more = !((value == 0 && (byte & 0x40) == 0) || (value == -1 && (byte & 0x40) != 0));
        unwind_integer(writer, byte | (more ? 0x80 : 0), 1);
    }
}
static __attribute__((noinline)) void unwind_rows_base(UnwindWriter* writer, const UnwindFunction* function, uint64_t cie)
{
    const uint64_t fde = writer->size;
    unwind_integer(writer, 0, 4); // patched record length
    unwind_integer(writer, (uint32_t)(fde + 4 - cie), 4);
    unwind_integer(writer, 0, 4); // relocated initial location
    unwind_integer(writer, function->size, 4);
    unwind_uleb(writer, 0);
    uint32_t previous = 0;
    uint32_t cfa_register = BUSTER_EMISSION_X86_RSP;
    int64_t cfa_offset = 8;
    uint32_t saved_registers[BUSTER_UNWIND_ROW_STATES];
    int64_t saved_offsets[BUSTER_UNWIND_ROW_STATES];
    uint32_t depth = 0;
    // The rows are the writer's input, apart from its output (unwind_write's contract): read once, not after each store.
    const EmissionFrameRow* rows = function->rows;
    const uint32_t row_count = function->row_count;
    for (uint32_t i = 0; i < row_count; i += 1)
    {
        const EmissionFrameRow row = rows[i];
        if (row.kind != EMISSION_FRAME_REMEMBER_STATE && row.offset != previous)
        {
            unwind_advance(writer, row.offset, &previous);
        }
        switch (row.kind)
        {
            case EMISSION_FRAME_CFA:
            {
                if (row.reg == cfa_register && row.value != cfa_offset)
                {
                    unwind_integer(writer, 0x0e, 1); // DW_CFA_def_cfa_offset
                    unwind_uleb(writer, (uint64_t)row.value);
                }
                else if (row.reg != cfa_register && row.value == cfa_offset)
                {
                    unwind_integer(writer, 0x0d, 1); // DW_CFA_def_cfa_register
                    unwind_uleb(writer, row.reg);
                }
                else if (row.reg != cfa_register)
                {
                    unwind_integer(writer, 0x0c, 1); // DW_CFA_def_cfa
                    unwind_uleb(writer, row.reg);
                    unwind_uleb(writer, (uint64_t)row.value);
                }
                cfa_register = row.reg;
                cfa_offset = row.value;
            } break;
            case EMISSION_FRAME_CFA_OFFSET:
            {
                unwind_integer(writer, 0x0e, 1);
                unwind_uleb(writer, (uint64_t)row.value);
                cfa_offset = row.value;
            } break;
            case EMISSION_FRAME_OFFSET:
            {
                // The CIE's data alignment is -8: a slot at CFA - 8n is n.
                const int64_t factored = -(row.value / 8);
                if (factored >= 0 && row.reg < 64)
                {
                    unwind_integer(writer, 0x80 | row.reg, 1); // DW_CFA_offset
                    unwind_uleb(writer, (uint64_t)factored);
                }
                else
                {
                    unwind_integer(writer, 0x11, 1); // DW_CFA_offset_extended_sf
                    unwind_uleb(writer, row.reg);
                    unwind_sleb(writer, factored);
                }
            } break;
            case EMISSION_FRAME_REGISTER:
            {
                unwind_integer(writer, 0x09, 1); // DW_CFA_register
                unwind_uleb(writer, row.reg);
                unwind_uleb(writer, (uint64_t)row.value);
            } break;
            case EMISSION_FRAME_RESTORE:
            {
                unwind_integer(writer, 0xc0 | row.reg, 1); // DW_CFA_restore, to the CIE's rule
            } break;
            case EMISSION_FRAME_SAME_VALUE:
            {
                unwind_integer(writer, 0x08, 1);
                unwind_uleb(writer, row.reg);
            } break;
            case EMISSION_FRAME_UNDEFINED:
            {
                unwind_integer(writer, 0x07, 1);
                unwind_uleb(writer, row.reg);
            } break;
            case EMISSION_FRAME_REMEMBER_STATE:
            {
                unwind_integer(writer, 0x0a, 1);
                saved_registers[depth] = cfa_register;
                saved_offsets[depth] = cfa_offset;
                depth += 1;
            } break;
            case EMISSION_FRAME_RESTORE_STATE:
            {
                unwind_integer(writer, 0x0b, 1);
                depth -= 1;
                cfa_register = saved_registers[depth];
                cfa_offset = saved_offsets[depth];
            } break;
        }
    }
    while ((writer->size & 7) != 0)
    {
        unwind_integer(writer, 0, 1);
    }
    if (writer->bytes != 0)
    {
        const uint32_t length = (uint32_t)(writer->size - fde - 4);
        memcpy(writer->bytes + fde, &length, 4);
    }
}
static void unwind_row_wide(UnwindWriter* writer, uint32_t prefix, uint32_t prefix_bytes, uint64_t value, uint64_t magnitude, bool signed_value)
{
    const uint32_t bits = 64u - (uint32_t)_lzcnt_u64(magnitude) + signed_value;
    const uint32_t leb_bytes = (bits + 6) / 7;
    const uint32_t count = prefix_bytes + leb_bytes;
    if (writer->bytes != 0)
    {
        const uint32_t shift = 8 * prefix_bytes;
        const uint64_t groups = _pdep_u64(value, UINT64_C(0x7f7f7f7f7f7f7f7f));
        const uint64_t continuing = _bzhi_u64(UINT64_C(0x8080808080808080), 8 * (leb_bytes - 1));
        const uint64_t encoded = groups | continuing;
        const uint64_t low = prefix | (encoded << shift);
        const uint64_t high = (encoded >> (64 - shift)) | (((value >> 56) & 0x7f) << shift);
        const __m128i packet = _mm_set_epi64x((int64_t)high, (int64_t)low);
        _mm_mask_storeu_epi8(writer->bytes + writer->size, (__mmask16)_bzhi_u32(0xffff, count), packet);
    }
    writer->size += count;
}
static inline void unwind_row_leb(UnwindWriter* writer, uint32_t prefix, uint32_t prefix_bytes, uint64_t value, bool signed_value)
{
    const uint64_t magnitude = signed_value && (int64_t)value < 0 ? ~value : value;
    if (magnitude < (signed_value ? 64u : 128u))
    {
        unwind_integer(writer, prefix | (((uint32_t)value & 0x7f) << (8 * prefix_bytes)), prefix_bytes + 1);
    }
    else
    {
        unwind_row_wide(writer, prefix, prefix_bytes, value, magnitude, signed_value);
    }
}
static inline __attribute__((always_inline)) void unwind_rows_impl(UnwindWriter* output, const UnwindFunction* function, uint64_t cie, bool emit)
{
    _Static_assert(BUSTER_EMISSION_X86_DWARF_REGISTERS <= 128, "CFI rule prefixes encode registers in one byte");
    UnwindWriter cursor = {
        .bytes = emit ? output->bytes : 0,
        .size = output->size,
    };
    UnwindWriter* const writer = &cursor;
    const uint64_t fde = writer->size;
    unwind_integer(writer, 0, 4); // patched record length
    unwind_integer(writer, (uint32_t)(fde + 4 - cie), 4);
    unwind_integer(writer, 0, 4); // relocated initial location
    unwind_integer(writer, function->size, 4);
    unwind_uleb(writer, 0);
    uint32_t previous = 0;
    uint32_t cfa_register = BUSTER_EMISSION_X86_RSP;
    int64_t cfa_offset = 8;
    uint32_t saved_registers[BUSTER_UNWIND_ROW_STATES];
    int64_t saved_offsets[BUSTER_UNWIND_ROW_STATES];
    uint32_t depth = 0;
    // The rows are the writer's input, apart from its output (unwind_write's contract): read once, not after each store.
    const EmissionFrameRow* rows = function->rows;
    const uint32_t row_count = function->row_count;
    for (uint32_t i = 0; i < row_count; i += 1)
    {
        const EmissionFrameRow row = rows[i];
        if (row.kind != EMISSION_FRAME_REMEMBER_STATE && row.offset != previous)
        {
            const uint32_t delta = row.offset - previous;
            if (delta < 64)
            {
                unwind_integer(writer, 0x40 | delta, 1); // DW_CFA_advance_loc
            }
            else if (delta < 256)
            {
                unwind_integer(writer, 2 | (delta << 8), 2); // DW_CFA_advance_loc1
            }
            else if (delta < 65536)
            {
                unwind_integer(writer, 3 | (delta << 8), 3); // DW_CFA_advance_loc2
            }
            else
            {
                const uint64_t instruction = 4 | ((uint64_t)delta << 8); // DW_CFA_advance_loc4
                if (writer->bytes != 0)
                {
                    memcpy(writer->bytes + writer->size, &instruction, 5);
                }
                writer->size += 5;
            }
            previous = row.offset;
        }
        switch (row.kind)
        {
            case EMISSION_FRAME_CFA:
            {
                if (row.reg == cfa_register && row.value != cfa_offset)
                {
                    unwind_row_leb(writer, 0x0e, 1, (uint64_t)row.value, false);
                }
                else if (row.reg != cfa_register && row.value == cfa_offset)
                {
                    unwind_integer(writer, 0x0d | ((uint32_t)row.reg << 8), 2);
                }
                else if (row.reg != cfa_register)
                {
                    unwind_row_leb(writer, 0x0c | ((uint32_t)row.reg << 8), 2, (uint64_t)row.value, false);
                }
                cfa_register = row.reg;
                cfa_offset = row.value;
            } break;
            case EMISSION_FRAME_CFA_OFFSET:
            {
                unwind_row_leb(writer, 0x0e, 1, (uint64_t)row.value, false);
                cfa_offset = row.value;
            } break;
            case EMISSION_FRAME_OFFSET:
            {
                // The CIE's data alignment is -8: a slot at CFA - 8n is n.
                const int64_t factored = -(row.value / 8);
                if (factored >= 0 && row.reg < 64)
                {
                    unwind_row_leb(writer, 0x80 | row.reg, 1, (uint64_t)factored, false);
                }
                else
                {
                    unwind_row_leb(writer, 0x11 | ((uint32_t)row.reg << 8), 2, (uint64_t)factored, true);
                }
            } break;
            case EMISSION_FRAME_REGISTER:
            {
                unwind_integer(writer, 0x09 | ((uint32_t)row.reg << 8) | ((uint32_t)row.value << 16), 3);
            } break;
            case EMISSION_FRAME_RESTORE:
            {
                unwind_integer(writer, 0xc0 | row.reg, 1); // DW_CFA_restore, to the CIE's rule
            } break;
            case EMISSION_FRAME_SAME_VALUE:
            {
                unwind_integer(writer, 0x08 | ((uint32_t)row.reg << 8), 2);
            } break;
            case EMISSION_FRAME_UNDEFINED:
            {
                unwind_integer(writer, 0x07 | ((uint32_t)row.reg << 8), 2);
            } break;
            case EMISSION_FRAME_REMEMBER_STATE:
            {
                unwind_integer(writer, 0x0a, 1);
                saved_registers[depth] = cfa_register;
                saved_offsets[depth] = cfa_offset;
                depth += 1;
            } break;
            case EMISSION_FRAME_RESTORE_STATE:
            {
                unwind_integer(writer, 0x0b, 1);
                depth -= 1;
                cfa_register = saved_registers[depth];
                cfa_offset = saved_offsets[depth];
            } break;
        }
    }
    const uint64_t end = (writer->size + 7) & ~UINT64_C(7);
    if (writer->bytes != 0)
    {
        _mm_mask_storeu_epi8(writer->bytes + writer->size, (__mmask16)_bzhi_u32(0xff, (uint32_t)(end - writer->size)), _mm_setzero_si128());
        const uint32_t length = (uint32_t)(end - fde - 4);
        memcpy(writer->bytes + fde, &length, 4);
    }
    output->size = end;
}
static __attribute__((noinline)) void unwind_rows_head(UnwindWriter* writer, const UnwindFunction* function, uint64_t cie)
{
    if (writer->bytes != 0)
    {
        unwind_rows_impl(writer, function, cie, true);
    }
    else
    {
        unwind_rows_impl(writer, function, cie, false);
    }
}
