// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Static census and three readings of the 13-place thought experiment.
#include "decode.c"

typedef struct Counts Counts;
struct Counts
{
    uint64_t negative;
    uint64_t long_form;
    uint64_t deep;
    uint64_t lea;
    uint64_t lea_long;
    uint64_t saves;
    uint64_t indexed;
    uint64_t evex;
    uint64_t incoming;
    uint64_t rsp;
    uint64_t insns;
    uint64_t code;
    uint64_t top[3];
    uint64_t pushes[6];
};

static int compare_u32(const void* a, const void* b)
{
    const uint32_t x = *(const uint32_t*)a;
    const uint32_t y = *(const uint32_t*)b;
    return (x > y) - (x < y);
}

// Work from sorted offsets. Combine equal keys and then sort multiplicities.
// Only a proxy. No claim that eight bytes of an object can move separately.
static uint32_t residual(uint32_t* depths, uint32_t n, uint32_t* freq, uint32_t mode)
{
    uint32_t groups = 0;
    uint32_t i = 0;
    while (i < n)
    {
        const uint32_t first = i;
        const uint32_t d = depths[i];
        i += 1;
        const uint32_t last = mode == 0 ? d : mode == 1 ? (d | 7u) : ((d - 1u) | 7u) + 1u;
        while (i < n && depths[i] <= last)
        {
            i += 1;
        }
        freq[groups++] = i - first;
    }
    qsort(freq, groups, sizeof(*freq), compare_u32);
    uint32_t misses = 0;
    for (i = 0; i + 13 < groups; i += 1)
    {
        misses += freq[i];
    }
    return misses;
}

static Counts census(const Image* image)
{
    Counts c = { 0 };
    const WfObj* const obj = &image->obj;
    const WfObjFunc* const funcs = obj->funcs.data;
    const WfObjInsn* const ins = obj->insns.data;
    uint32_t* const depths = allocate(obj->insns.count, sizeof(*depths));
    uint32_t* const freq = allocate(obj->insns.count, sizeof(*freq));
    for (uint32_t k = 0; k < obj->funcs.count; k += 1)
    {
        const WfObjFunc* const f = &funcs[k];
        const uint8_t saves = image->saves[k];
        c.pushes[saves] += 1;
        c.insns += f->insn_count;
        uint32_t n = 0;
        for (uint32_t i = f->insn_first; i < f->insn_end; i += 1)
        {
            const Reference r = image->refs[i];
            c.code += ins[i].padding ? 0 : ins[i].size;
            if (r.base_bp && r.disp < 0)
            {
                const uint32_t depth = (uint32_t)-(int64_t)r.disp;
                depths[n++] = depth;
                c.negative += 1;
                c.long_form += r.bytes == 4;
                c.deep += depth > 128;
                c.lea += r.lea;
                c.lea_long += r.lea && r.bytes == 4;
                c.saves += depth <= saves * 8u;
                c.indexed += r.indexed;
                c.evex += r.evex;
                require(r.evex || (r.bytes == 4) == (depth > 128), "disp8 boundary", ins[i].addr);
            }
            else
            {
                c.incoming += r.base_bp;
                c.rsp += !r.base_bp && r.width != 0;
            }
        }
        qsort(depths, n, sizeof(*depths), compare_u32);
        for (uint32_t mode = 0; mode < 3; mode += 1)
        {
            c.top[mode] += residual(depths, n, freq, mode);
        }
    }
    free(depths);
    free(freq);
    return c;
}

#ifndef BUSTER_FRAME_LIBRARY
int main(int argc, char** argv)
{
    if (argc == 1)
    {
        puts("arm\tunit\ttext\tfns\tinsns\tcode_bytes\ttables\trbp_neg\tdisp32\tdepth_gt128\tlea\tlea32\tsaved_area\tindexed\tevex\trbp_nonneg\trsp\tmiss_exact\tmiss_floor\tmiss_ceil\tpush0\tpush1\tpush2\tpush3\tpush4\tpush5");
    }
    else
    {
        require(argc == 4, "usage: census ARM UNIT OBJECT", argc);
        Image image = { 0 };
        decode(&image, argv[3]);
        const Counts c = census(&image);
        const WfObj* const obj = &image.obj;
        printf("%s\t%s\t%" PRIu64 "\t%u\t%" PRIu64 "\t%" PRIu64 "\t%u", argv[1], argv[2],
               obj->sections[obj->text_section].sh_size, obj->funcs.count, c.insns, c.code, obj->tables.count);
        const uint64_t rest[] = { c.negative, c.long_form, c.deep, c.lea, c.lea_long, c.saves, c.indexed, c.evex,
                                  c.incoming, c.rsp, c.top[0], c.top[1], c.top[2] };
        for (size_t i = 0; i < sizeof(rest) / sizeof(*rest); i += 1)
        {
            printf("\t%" PRIu64, rest[i]);
        }
        for (uint32_t j = 0; j < 6; j += 1)
        {
            printf("\t%" PRIu64, c.pushes[j]);
        }
        putchar('\n');
        release(&image);
    }
    return EXIT_SUCCESS;
}
#endif
