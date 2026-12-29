// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Included in the result loop, after all compilation, execution and verdict work.
{
    static const char* const names[] = { "pass", "known", "new", "fixed", "changed" };
    _Static_assert(BUSTER_SEMA_VERDICTS == sizeof names / sizeof names[0], "verdict map");
    printf("CELL\t%u\t", i);
    sema_print_cell(stdout, cell);
    if (!sema_matrices[cell.matrix].crossed)
    {
        printf("\t-");
    }
    printf("\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",
           expected.answer[i].bytes, got[i].bytes, sema_outcome_names[outcomes[i]],
           names[verdicts[i]], known.issue[i].bytes, known.slice[i].bytes, known.answer[i].bytes);
}
