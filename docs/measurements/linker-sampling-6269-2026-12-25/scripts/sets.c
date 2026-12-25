// sets.c: whether pass_rate.c's rates are right on average. It makes 40 sets of samples of each kind, whose truth is simulated by itself,
// and prints the mean of the rates that it gets from the sets, and in how many sets its bound isn't below the truth.
//   clang -O3 -march=native -I tools/wavefront sets.c -o sets -lm -lpthread
#define main pass_rate_main
#include PASS_RATE
#undef main
int main(void)
{
    static const struct { const char* name; uint32_t size, block; double noise, shared, favour; } made[] = {
        { "30 rounds, no effect of a hold", 30u, 1u, 0.012, 0.0, 0.0 },
        { "30 rounds, an effect of 0.3%", 30u, 1u, 0.012, 0.0, 0.003 },
        { "68 rounds in blocks of four, 0.6%", 68u, 4u, 0.03, 1.0 / 3.0, 0.006 },
        { "100 rounds in blocks of ten, 0.6%", 100u, 10u, 0.03, 1.0 / 3.0, 0.006 },
    };
    enum { SETS = 40, OUTER = 40, INNER = 500 };
    for (uint32_t m = 0u; m < 4u; m += 1u)
    {
        double truth[RATE_SIZES] = { 0 }, mean[RATE_SIZES] = { 0 }; uint32_t covered[RATE_SIZES] = { 0 };
        uint64_t random = 77u + m;
        static RateKind kind, anew_kind;
        static double anew_rounds[BUSTER_LINKER_SAMPLES + 1u][3];
        for (uint32_t s = 0u; s < SETS; s += 1u)
        {
            memset(&kind, 0, sizeof(kind));
            RateRow row = { .block = made[m].block, .holds = 4u, .noise = made[m].noise, .shared = made[m].shared, .favour = made[m].favour, .kind = &kind };
            row.rounds = malloc(4u * made[m].size * sizeof(double[3]));
            for (uint32_t others = 0u; others < 5u; others += 1u) // five rows of a kind, with four holds each; the last one is judged
            {
                for (uint32_t h = 0u; h < 4u; h += 1u) { rate_make(&row, row.rounds + h * made[m].size, made[m].size, &random); row.ends[h] = (h + 1u) * made[m].size; }
                rate_settle(&row);
            }
            rate_effects(&kind);
            if (s == 0u) { RateRow real = row; real.made = true; const RateCounts c = rate_run(&real, 40000u, 1000000u); for (uint32_t k = 1u; k < RATE_SIZES; k += 1u) { truth[k] = (double)c.passed[k] / 40000.0; } }
            const RateCounts c = rate_run(&row, 4000u, s);
            double bounds[RATE_SIZES][OUTER];
            for (uint32_t i = 0u; i < OUTER; i += 1u) { const RateRow a = rate_anew(&row, &random, anew_rounds, &anew_kind); const RateCounts r = rate_run(&a, INNER, i + 1u); for (uint32_t k = 1u; k < RATE_SIZES; k += 1u) { bounds[k][i] = rate_bound(r.passed[k], INNER); } }
            for (uint32_t k = 1u; k < RATE_SIZES; k += 1u) { mean[k] += (double)c.passed[k] / 4000.0 / SETS; qsort(bounds[k], OUTER, sizeof(double), rate_least); covered[k] += bounds[k][OUTER * 95 / 100 - 1] >= truth[k] ? 1u : 0u; }
            free(row.rounds);
        }
        printf("%-36s", made[m].name);
        for (uint32_t k = 1u; k < RATE_SIZES; k += 1u) { printf(" | %.1f%% slower: truth %.2f%%, on average %.2f%%, bound holds in %u of %u", 100.0 * rate_slower[k], 100.0 * truth[k], 100.0 * mean[k], covered[k], SETS); }
        puts("");
        fflush(stdout);
    }
    return 0;
}
