// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Controls for the *generated* programs. Never used to time the compiler.
// A nonzero seed varies only gaps between functions. In another experiment,
// save the lengths on base and fill any savings with INT3 after the symbol on fast.
#include <stdio.h>
#include <stdlib.h>

static uint32_t trial_gap(const WfEngine* eng)
{
    static uint64_t ordinal;
    const char* const v = getenv("BUSTER_TRIAL_SEED");
    const unsigned seed = v == NULL ? 0u : (unsigned)strtoul(v, NULL, 10);
    uint32_t bytes = 0u;
    ordinal += 1u;
    if (seed != 0u && eng->fn_align_count == 0u)
    {
        // The placement-only series from the register experiments, 16-byte multiples.
        const uint64_t word = (2u * ordinal + 1u) * (2u * seed + 1u) * UINT64_C(0x9e3779b97f4a7c15);
        bytes = (uint32_t)(word >> 62) * 16u;
    }
    if (eng->text_used > UINT32_MAX - bytes - 15u)
    {
        abort();
    }
    return bytes;
}

static void trial_after(WfEngine* eng, uint32_t id, uint32_t start, uint32_t bytes)
{
    static FILE* map;
    const char* const save = getenv("BUSTER_TRIAL_SAVE");
    const char* const use = getenv("BUSTER_TRIAL_USE");
    if (save != NULL || use != NULL)
    {
        if (map == NULL)
        {
            map = fopen(save != NULL ? save : use, save != NULL ? "w" : "r");
        }
        if (map == NULL || (save != NULL && use != NULL) || eng->text_used != start + bytes)
        {
            abort();
        }
        if (save != NULL)
        {
            if (fprintf(map, "%u\t%u\t%u\n", id, start, bytes) < 0 || fflush(map) != 0)
            {
                abort();
            }
        }
        else
        {
            uint32_t expected_id, offset, length;
            if (fscanf(map, "%u%u%u", &expected_id, &offset, &length) != 3 || id != expected_id || offset != start ||
                length < bytes || (uint64_t)start + length > eng->text_cap)
            {
                abort();
            }
            memset(eng->text + eng->text_used, 0xcc, length - bytes);
            eng->text_used += length - bytes;
        }
    }
}
