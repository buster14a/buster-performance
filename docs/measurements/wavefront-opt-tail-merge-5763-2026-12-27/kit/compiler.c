// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check the three compiler counter files in the record and reproduce the per-event medians.
#define main unused_wob_main
#include <buster/tools/dev/opt_bench.c>
#undef main

enum
{
    rounds = 28,
    arms = 4,
    groups = 4,
    counters = 16,
    user_kernel = counters,
    l2_data_miss,
    live,
    match,
    allocation,
    emission,
    encoding,
    consecutive,
    b2,
    allocation_layout,
    allocation_layout_encode,
    metrics
};

static const char* const builds[arms] = { "base", "fast", "zero", "wide" };
static const char* const names[metrics] = {
    "cycles:u",
    "cycles:k",
    "instructions:u",
    "branches:u",
    "branch-misses:u",
    "L1-dcache-loads:u",
    "L1-dcache-load-misses:u",
    "L1-icache-load-misses:u",
    "op_cache_hit_miss.all_op_cache_accesses:u",
    "op_cache_hit_miss.op_cache_miss:u",
    "l2_cache_req_stat.dc_access_in_l2:u",
    "l2_cache_req_stat.dc_hit_in_l2:u",
    "ic_tag_hit_miss.all_instruction_cache_accesses:u",
    "ic_tag_hit_miss.instruction_cache_miss:u",
    "de_no_dispatch_per_slot.no_ops_from_frontend:u",
    "de_no_dispatch_per_slot.backend_stalls:u",
    "user+kernel",
    "L2DC_miss",
    "K-LiveDCE",
    "K-Match",
    "K-RA",
    "K-Emit",
    "K-Enc",
    "consecutive_reads",
    "B2",
    "RA+Emit",
    "RA+Emit+Enc",
};
static double results[metrics][arms][rounds];
static char digest[arms][65];
static unsigned size[arms];

static void require(bool ok, const char* message)
{
    if (!ok)
    {
        fprintf(stderr, "failed to validate %s\n", message);
        exit(1);
    }
}

static void read_file(unsigned index)
{
    static const char* const files[] = { "compile/cold.txt", "compile/icache.txt", "compile/stages.txt" };
    const char* const path = files[index];
    const bool stages = index == 2u;
    FILE* const file = fopen(path, "r");
    require(file != NULL, path);
    char label[32];
    for (unsigned a = 0u; a < arms; a += 1u)
    {
        char hash[65], object[256], expected[32];
        snprintf(expected, sizeof(expected), "/%s.o", builds[a]);
        require(fscanf(file, "%64[0-9a-f] %255s ", hash, object) == 2 && strlen(hash) == 64u && strrchr(object, '/') != NULL &&
                strcmp(strrchr(object, '/'), expected) == 0 && (index == 0u || strcmp(hash, digest[a]) == 0), path);
        memcpy(digest[a], hash, sizeof(hash));
        if (!stages)
        {
            unsigned bytes;
            require(fscanf(file, "text %31s %u ", label, &bytes) == 2 && strcmp(label, builds[a]) == 0 && bytes > 0u &&
                    (index == 0u || size[a] == bytes), path);
            size[a] = bytes;
        }
    }

    for (unsigned r = 0u; r < rounds; r += 1u)
    {
        for (unsigned g = 0u; g < (index == 0u ? groups - 1u : 1u); g += 1u)
        {
            for (unsigned j = 0u; j < arms; j += 1u)
            {
                static const unsigned offsets[] = { 0u, 1u, 3u, 2u };
                const unsigned a = (r + g + offsets[j]) % arms;
                unsigned round;
                if (stages)
                {
                    unsigned direct, functions;
                    require(fscanf(file, "%u %31s stages %u %u", &round, label, &direct, &functions) == 4 &&
                            round == r && strcmp(label, builds[a]) == 0 && direct == 1u && functions == 1692u, path);
                    for (unsigned t = live; t <= consecutive; t += 1u)
                    {
                        unsigned long cycles;
                        require(fscanf(file, "%lu ", &cycles) == 1 && cycles > 0u, path);
                        results[t][a][r] = (double)cycles;
                    }
                    results[b2][a][r] = results[live][a][r] + results[match][a][r] + results[allocation][a][r];
                    results[allocation_layout][a][r] = results[allocation][a][r] + results[emission][a][r];
                    results[allocation_layout_encode][a][r] = results[allocation_layout][a][r] + results[encoding][a][r];
                }
                else
                {
                    for (unsigned k = 0u; k < 4u; k += 1u)
                    {
                        const unsigned t = (index == 0u ? g : 3u) * 4u + k;
                        unsigned group;
                        char event[128];
                        unsigned long count, runtime;
                        double coverage;
                        require(fscanf(file, "%u %u %31s %127s %lu %lu %lf ", &round, &group, label, event, &count, &runtime, &coverage) == 7 &&
                                round == r && g == group && strcmp(label, builds[a]) == 0 && strcmp(event, names[t]) == 0 &&
                                count > 0u && runtime > 0u && coverage == 100.0, path);
                        results[t][a][r] = (double)count;
                    }
                    if (index == 0u && g == 2u)
                    {
                        results[user_kernel][a][r] = results[0][a][r] + results[1][a][r];
                        results[l2_data_miss][a][r] = results[10][a][r] - results[11][a][r];
                    }
                }
            }
        }
    }
    require(fgetc(file) == EOF && !ferror(file) && fclose(file) == 0, path);
}

int main(void)
{
    for (unsigned i = 0u; i < 3u; i += 1u)
    {
        read_file(i);
    }
    puts("event\tbuild\tbase\tcandidate\tdifference\tratio\tlo95\thi95\tp\tbase_iqr\tcandidate_iqr");
    for (unsigned t = 0u; t < metrics; t += 1u)
    {
        for (unsigned a = 1u; a < arms; a += 1u)
        {
            WobStats s;
            require(wob_compute_stats(results[t][0], results[t][a], rounds, &s), "statistics");
            printf("%s\t%s\t%.1f\t%.1f\t%.1f\t%.7f\t%.7f\t%.7f\t%.7g\t%.1f\t%.1f\n", names[t], builds[a],
                   s.med_a, s.med_b, s.med_b - s.med_a, s.ratio_med, s.ci_lo, s.ci_hi, s.wilcoxon_p, s.iqr_a, s.iqr_b);
        }
    }
    return 0;
}
