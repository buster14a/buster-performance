#define _GNU_SOURCE
#include <x86intrin.h>
#include "buster/compiler/dominators_benchmark.c"

static int run_digest(const char* cfg_path)
{
    Arena inputs = arena_reserve(BUSTER_DOMINATOR_TEST_BYTES);
    Arena output = arena_reserve(BUSTER_DOMINATOR_TEST_BYTES);
    Arena scratch = arena_reserve(BUSTER_DOMINATOR_TEST_BYTES);
    FILE* f = fopen(cfg_path, "rb");
    if (!f) { fprintf(stderr, "cannot open %s\n", cfg_path); return 1; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* text = arena_push(&inputs, (uint64_t)sz, 64);
    if (fread(text, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); return 1; }
    fclose(f);
    DominatorExport exp = {0};
    if (!dominators_export_read(&inputs, text, (uint64_t)sz, &exp)) { fprintf(stderr, "bad export\n"); return 1; }

    const uint32_t modes[3] = { 0, BUSTER_DOMINATOR_LOOPS, BUSTER_DOMINATOR_FRONTIERS | BUSTER_DOMINATOR_LOOPS };
    const char* names[3] = { "tree", "loops", "all" };
    for (int m = 0; m < 3; m++)
    {
        uint64_t h = UINT64_C(0xcbf29ce484222325);
        for (uint32_t i = 0; i < exp.count; i++)
        {
            uint64_t out_mark = output.length;
            uint64_t scr_mark = scratch.length;
            DominatorOptions opt = dominators_options();
            opt.outputs = modes[m];
            Dominators res = {0};
            if (dominators_analyze(&output, &scratch, &exp.graphs[i].cfg, opt, &res) != DOMINATOR_OK)
            {
                fprintf(stderr, "FAILED on graph %u mode %s\n", i, names[m]);
                return 1;
            }
            if (scratch.length != scr_mark)
            {
                fprintf(stderr, "SCRATCH LEAK on graph %u mode %s\n", i, names[m]);
                return 1;
            }
            uint64_t d = dominator_test_digest(&res);
            h = (h ^ d) * UINT64_C(0x100000001b3);
            arena_pop_to(&output, out_mark);
        }
        printf("digest %-5s graphs=%u hash=0x%016" PRIx64 "\n", names[m], exp.count, h);
    }
    return 0;
}

static int run_deep(void)
{
    Arena inputs = arena_reserve(BUSTER_DOMINATOR_TEST_BYTES);
    Arena output = arena_reserve(BUSTER_DOMINATOR_TEST_BYTES);
    Arena scratch = arena_reserve(BUSTER_DOMINATOR_TEST_BYTES);
    for (uint32_t h = 8; h <= 16384; h *= 2)
    {
        uint64_t in_mark = inputs.length;
        uint32_t count = 2 * h + 1;
        uint32_t ec = h + 2 * h;
        DominatorTestEdge* edges = arena_push_array(&inputs, ec, sizeof(DominatorTestEdge), _Alignof(DominatorTestEdge));
        uint32_t ei = 0;
        for (uint32_t i = 0; i < h; i++) edges[ei++] = (DominatorTestEdge){i, i + 1};
        for (uint32_t i = 0; i < h; i++)
        {
            edges[ei++] = (DominatorTestEdge){h, h + 1 + i};
            edges[ei++] = (DominatorTestEdge){1, h + 1 + i};
        }
        DominatorCfg cfg;
        dominator_test_cfg(&inputs, count, 0, edges, ei, &cfg);
        DominatorOptions opt = dominators_options();
        opt.outputs = 0;
        Dominators res = {0};
        uint64_t out_mark = output.length;
        if (dominators_analyze(&output, &scratch, &cfg, opt, &res) != DOMINATOR_OK) return 1;
        for (uint32_t i = 0; i <= h; i++)
        {
            uint32_t want = i == 0 ? 0 : i - 1;
            if (res.idom[i] != want) { fprintf(stderr, "deep h=%u chain %u got %u want %u\n", h, i, res.idom[i], want); return 1; }
        }
        for (uint32_t i = h + 1; i < count; i++)
        {
            if (res.idom[i] != 1) { fprintf(stderr, "deep h=%u leaf %u got %u want 1\n", h, i, res.idom[i]); return 1; }
        }
        arena_pop_to(&output, out_mark);
        // Quick timing (7 warm batches)
        uint32_t reps = h < 128 ? 512 : (h < 2048 ? 64 : 8);
        double best = 1e18;
        for (int s = 0; s < 7; s++)
        {
            uint64_t t0 = __rdtsc();
            for (uint32_t r = 0; r < reps; r++)
            {
                dominators_analyze(&output, &scratch, &cfg, opt, &res);
                arena_pop_to(&output, out_mark);
            }
            uint64_t dt = __rdtsc() - t0;
            double per = (double)dt / ((double)reps * count);
            if (per < best) best = per;
        }
        printf("deep h=%5u blocks=%5u: %.2f ticks/block\n", h, count, best);
        arena_pop_to(&inputs, in_mark);
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc > 1 && strcmp(argv[1], "test") == 0) return run_dominator_tests(argc - 2, argv + 2);
    if (argc > 1 && strcmp(argv[1], "digest") == 0 && argc > 2) return run_digest(argv[2]);
    if (argc > 1 && strcmp(argv[1], "deep") == 0) return run_deep();
    return run_dominator_benchmark(argc - 1, argv + 1);
}
