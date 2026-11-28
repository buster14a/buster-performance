// Development tool: the direct path's token stream of a file, printed so that two fronts' streams compare (names by
// their text, literals by their bytes, pooled numbers by their value). Not part of the product.
//   tokdump [--small] [--step N] [--raw] [--c23] [--predefines FILE] [-I DIR]... [-S DIR]... FILE
#define _GNU_SOURCE
#include "buster/compiler/c_direct.h"
#include "buster/compiler/c_direct_lex.c"

// Every feature query answered the same way by both fronts: by the name's length.
static uint32_t answer(void* context, uint32_t query, const uint8_t* name, uint32_t length)
{
    (void)context; (void)query; (void)name;
    return length & 1u;
}

int main(int argc, char** argv)
{
    bool small = false;
    bool raw = false;
    bool c23 = false;
    bool strict = false;
    bool noplace = false;
    static char defines[65536];
    uint64_t defines_length = 0;
    uint32_t step = 0;
    const char* predefines = NULL;
    const char* path = NULL;
    const char* dirs[64];
    bool dir_system[64];
    uint32_t dir_count = 0;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--small") == 0) { small = true; }
        else if (strcmp(argv[i], "--raw") == 0) { raw = true; }
        else if (strcmp(argv[i], "--c23") == 0) { c23 = true; }
        else if (strcmp(argv[i], "--strict") == 0) { strict = true; }
        else if (strcmp(argv[i], "--noplace") == 0) { noplace = true; }
        else if (strcmp(argv[i], "--define") == 0 && i + 1 < argc) { defines_length += (uint64_t)snprintf(defines + defines_length, sizeof(defines) - 256u - defines_length, "#define %s\n", argv[++i]); }
        else if (strcmp(argv[i], "--step") == 0 && i + 1 < argc) { step = (uint32_t)atoi(argv[++i]); }
        else if (strcmp(argv[i], "--predefines") == 0 && i + 1 < argc) { predefines = argv[++i]; }
        else if (strcmp(argv[i], "-I") == 0 && i + 1 < argc) { dir_system[dir_count] = false; dirs[dir_count++] = argv[++i]; }
        else if (strcmp(argv[i], "-S") == 0 && i + 1 < argc) { dir_system[dir_count] = true; dirs[dir_count++] = argv[++i]; }
        else { path = argv[i]; }
    }
    (void)step;
    FastArena arena = { 0 };
    FastArena scratch = { 0 };
    bool ok = path != NULL && fast_arena_init(&arena, UINT64_C(32) * 1024u * 1024u, true) && fast_arena_init(&scratch, UINT64_C(6) * 1024u * 1024u, true);
    FastPP* pp = ok ? (FastPP*)fast_arena_alloc(&scratch, sizeof(FastPP), 64) : NULL;
    ok = pp != NULL && fast_pp_init(pp, &arena, &scratch, small);
    if (ok)
    {
        fast_pp_set_language(pp, c23, strict, strict, strict, 0);
        pp->base_file = path;
        pp->feature_query = answer;
#ifdef BUSTER_FSCAN_STEP_BLOCKS
        if (step != 0) { pp->scan_step = step; }
#endif
        for (uint32_t i = 0; i < dir_count; i += 1) { fast_pp_add_dir(pp, dirs[i], dir_system[i]); }
        pp->angled_first = 0;
        pp->in_predefines = true;
        if (predefines != NULL) { ok = fast_pp_run_file(pp, predefines, false, true, -1, NULL); }
        if (ok)
        {
            static char eval[] = "#define __FLT_EVAL_METHOD__ 0\n                                                                                                                                ";
            ok = fast_pp_run_buffer(pp, "<predefines>", eval, 30);
        }
        pp->in_predefines = false;
        if (ok && defines_length != 0) { ok = fast_pp_run_buffer(pp, "<command line>", defines, defines_length); }
    }
    if (ok)
    {
        const int fd = open(path, O_RDONLY | O_CLOEXEC);
        struct stat st;
        ok = fd >= 0 && fstat(fd, &st) == 0 && fast_pp_run_file(pp, path, true, false, fd, &st);
    }
    if (pp != NULL)
    {
        for (uint32_t i = 0; i < pp->out_count; i += 1)
        {
            const uint8_t kind = pp->out_kind[i];
            const uint32_t data = pp->out_data[i];
            if (raw)
            {
                printf("%u %u\n", kind, data);
            }
            else if (kind == FTOK_IDENT)
            {
                const FastIdentEntry* e = &pp->idents.entries[data];
                printf("%u id %.*s\n", kind, (int)e->length, pp->idents.strings + e->str_offset);
            }
            else if (kind == FTOK_STR_LIT)
            {
                const FastLitSlice sl = pp->lit_slices[data];
                printf("%u str %u e%u c%u ", kind, sl.length, (unsigned)sl.escaped, (unsigned)((pp->lit_coded[data >> 6] >> (data & 63u)) & 1u));
                for (uint32_t b = 0; b < sl.length; b += 1) { printf("%02x", (uint8_t)pp->lit_bytes[sl.offset + b]); }
                printf("\n");
            }
            else if (kind == FTOK_INT_I64 || kind == FTOK_INT_U64 || kind == FTOK_FLOAT_LIT || kind == FTOK_FLOAT80)
            {
                printf("%u pool %llx\n", kind, (unsigned long long)pp->num_pool[data]);
            }
            else if (noplace && (kind == FTOK_KW_FOR || kind == FTOK_KW_WHILE))
            {
                printf("%u placed\n", kind);
            }
            else
            {
                printf("%u %u\n", kind, data);
            }
        }
        printf("count %u bail %s\n", pp->out_count, pp->bailout ? pp->bailout_reason : (ok ? "-" : "(failed)"));
    }
    return 0;
}
