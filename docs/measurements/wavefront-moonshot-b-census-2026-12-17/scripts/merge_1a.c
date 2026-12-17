// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Joins 5 independent Sub-Census 1A timing runs per unity workload into unity_1a.tsv,
// asserting exact identity of job order, definition ID, parent, tokens, pass, and ref_kind across all 5 runs.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_JOBS 8192u

typedef struct Row
{
    uint32_t def_id;
    uint32_t parent;
    uint32_t tokens;
    uint32_t pass;
    uint32_t ref_kind;
    uint32_t params_lazy;
    uint64_t ticks[5];
    uint64_t off[5];
} Row;

static Row rows[MAX_JOBS];

int main(int argc, char** argv)
{
    int exit_code = 0;
    if (argc != 7)
    {
        fprintf(stderr, "usage: %s WORKLOAD run1.txt run2.txt run3.txt run4.txt run5.txt\n", argv[0]);
        exit_code = 2;
    }
    else
    {
        const char* wname = argv[1];
        uint32_t n = 0u;
        for (int r = 0; r < 5; r += 1)
        {
            FILE* f = fopen(argv[2 + r], "r");
            assert(f != NULL);
            char line[256];
            uint32_t idx = 0u;
            while (fgets(line, sizeof(line), f) != NULL)
            {
                if (strncmp(line, "p1a_job ", 8) != 0) continue;
                uint32_t def_id = 0u, parent = 0u, tokens = 0u, pass = 0u, ref_kind = 0u, params_lazy = 0u;
                unsigned long long ticks = 0u, off = 0u;
                int got = sscanf(line + 8, "%u %u %u %u %u %u %llu %llu",
                                 &def_id, &parent, &tokens, &pass, &ref_kind, &params_lazy, &ticks, &off);
                assert(got == 8 && idx < MAX_JOBS);
                if (r == 0)
                {
                    rows[idx].def_id = def_id;
                    rows[idx].parent = parent;
                    rows[idx].tokens = tokens;
                    rows[idx].pass = pass;
                    rows[idx].ref_kind = ref_kind;
                    rows[idx].params_lazy = params_lazy;
                    rows[idx].ticks[0] = ticks;
                    rows[idx].off[0] = off;
                }
                else
                {
                    assert(rows[idx].def_id == def_id);
                    assert(rows[idx].parent == parent);
                    assert(rows[idx].tokens == tokens);
                    assert(rows[idx].pass == pass);
                    assert(rows[idx].ref_kind == ref_kind);
                    assert(rows[idx].params_lazy == params_lazy);
                    rows[idx].ticks[r] = ticks;
                    rows[idx].off[r] = off;
                }
                idx += 1u;
            }
            fclose(f);
            if (r == 0) n = idx;
            else assert(idx == n);
        }
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            const Row* const row = &rows[i];
            printf("%s\t%u\t%u\t%u\t%u\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
                   wname, row->def_id, row->parent, row->tokens, row->pass, row->ref_kind, row->params_lazy,
                   (unsigned long long)row->ticks[0], (unsigned long long)row->ticks[1], (unsigned long long)row->ticks[2],
                   (unsigned long long)row->ticks[3], (unsigned long long)row->ticks[4],
                   (unsigned long long)row->off[0], (unsigned long long)row->off[1], (unsigned long long)row->off[2],
                   (unsigned long long)row->off[3], (unsigned long long)row->off[4]);
        }
    }
    return exit_code;
}
