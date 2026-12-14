// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "buster/compiler/c_tape_g.c"
#include <inttypes.h>

static int64_t read_leb(const uint8_t** cursor, bool is_signed)
{
    uint64_t result = 0;
    unsigned shift = 0;
    uint8_t byte;
    do
    {
        byte = *(*cursor)++;
        result |= (uint64_t)(byte & 127u) << shift;
        shift += 7;
    } while (byte & 128u);
    if (is_signed && (byte & 64u))
        result |= UINT64_MAX << shift;
    return (int64_t)result;
}

static uint64_t checked, constant_count;

static bool check_batch(int64_t line_delta, uint32_t pc_delta, uint32_t count, bool files, bool compact)
{
    uint64_t places[24] = {0};
    uint32_t addresses[24] = {0}, file_numbers[2] = {1, 2};
    uint8_t bytes[256] = {0};
    TapeDwarf dwarf = { .row = bytes, .row_places = places, .row_addresses = addresses, .file_numbers = file_numbers };
    const uint64_t first_line = 100000;
    places[0] = first_line | BUSTER_TAPE_PLACE_PROLOGUE;
    for (uint32_t i = 1; i <= count; ++i)
    {
        places[i] = (uint64_t)((int64_t)first_line + i * line_delta) | ((uint64_t)(files && (i & 1u)) << 32);
        places[i] |= (i & 1u) == 0 ? BUSTER_TAPE_PLACE_PROLOGUE : 0;
        addresses[i] = i * pc_delta;
    }
    tape_dwarf_rows_encode(&dwarf, count);

    uint32_t rows = 0, constants = 0;
    uint64_t address = 0, line = first_line, file = 0;
    bool prologue = false;
    const uint8_t* p = bytes;
    while (p < dwarf.row)
    {
        const uint8_t op = *p++;
        if (op >= 13)
        {
            address += (op - 13u) / 14u;
            line = (uint64_t)((int64_t)line - 5 + (op - 13u) % 14u);
            ++rows;
            if (rows > count || address != addresses[rows] ||
                line != (uint32_t)places[rows] || file != (files && (rows & 1u)) || prologue != ((rows & 1u) != 0))
                return false;
            prologue = false;
        }
        else if (op == 2)
            address += (uint64_t)read_leb(&p, false);
        else if (op == 3)
            line = (uint64_t)((int64_t)line + read_leb(&p, true));
        else if (op == 4)
            file = (uint64_t)read_leb(&p, false);
        else if (op == 8)
        {
            address += 17;
            ++constants;
        }
        else if (op == 10)
            prologue = true;
        else
            return false;
    }
    int64_t special_line = line_delta >= -5 && line_delta <= 8 ? line_delta : 0;
    uint32_t max_advance = (255u - 13u - (uint32_t)(special_line + 5)) / 14u;
    uint32_t expected = compact && pc_delta > max_advance && pc_delta <= max_advance + 17 ? count : 0;
    checked += rows;
    constant_count += constants;
    return rows == count && constants == expected;
}

int main(int argc, char** argv)
{
    if (argc != 2 || (strcmp(argv[1], "base") != 0 && strcmp(argv[1], "head") != 0))
        return 2;
    bool compact = strcmp(argv[1], "head") == 0;
    const int64_t lines[] = { -8193, -8192, -65, -64, -6, -5, -4, -1, 0, 1, 7, 8, 9, 63, 64, 8191, 8192 };
    const uint32_t far[] = { 16382, 16383, 16384, 16385, 65535, 1000000 };
    for (unsigned l = 0; l < sizeof(lines) / sizeof(lines[0]); ++l)
        for (unsigned a = 0; a < 151 + sizeof(far) / sizeof(far[0]); ++a)
            for (unsigned n = 1; n <= 8; ++n)
                for (unsigned files = 0; files < 2; ++files)
                {
                    uint32_t advance = a < 151 ? a : far[a - 151];
                    if (!check_batch(lines[l], advance, n, files != 0, compact))
                    {
                        fprintf(stderr, "failed: line %" PRId64 ", address %u, %u rows, file changes %u\n", lines[l], advance, n, files);
                        return 1;
                    }
                }
    printf("%" PRIu64 " checked rows, %" PRIu64 " constant advances\n", checked, constant_count);
    return 0;
}
