// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Observation build only. Count distinct 4 KiB pages covered by each table's accessed rows.
typedef struct TableUse TableUse;
struct TableUse
{
    uint8_t seen[8192];
    uint32_t pages;
};

typedef struct JumpUse JumpUse;
struct JumpUse
{
    TableUse names;
    TableUse targets;
    TableUse scopes;
    TableUse repeats;
    uint64_t readers;
    uint64_t fresh;
    uint64_t reused;
    uint64_t origin_scans;
    uint64_t address_hits;
    uint64_t direct_hits;
    uint64_t computed_hits;
    uint64_t current_rows;
    uint64_t jump_windows;
    uint64_t jump_origins;
    uint64_t jump_names;
    uint64_t jump_grammar;
    uint64_t jump_scope_tokens;
    uint64_t jump_steps;
    uint64_t jump_lists;
    uint64_t jump_copies;
};

static JumpUse jump_use;

static void observe_rows(TableUse* use, const void* rows, uint64_t first, uint64_t past, uint64_t size)
{
    if (past > first)
    {
        const uint64_t low = (uintptr_t)rows & 4095u;
        const uint64_t begin = (low + first * size) >> 12;
        const uint64_t end = (low + past * size - 1u) >> 12;
        if (rows == NULL || end >= sizeof(use->seen))
        {
            __builtin_trap();
        }
        for (uint64_t i = begin; i <= end; i += 1u)
        {
            use->pages += use->seen[i] == 0u ? 1u : 0u;
            use->seen[i] = 1u;
        }
    }
}

static void report_rows(void)
{
    const JumpUse* const u = &jump_use;
    fprintf(stderr, "jump-rows\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%u\t%u\t%u\t%u\n",
            u->readers, u->fresh, u->reused, u->origin_scans, u->address_hits, u->direct_hits, u->computed_hits, u->current_rows,
            u->jump_windows, u->jump_origins, u->jump_names, u->jump_grammar, u->jump_scope_tokens, u->jump_steps, u->jump_lists, u->jump_copies,
            u->names.pages, u->targets.pages, u->scopes.pages, u->repeats.pages);
}
