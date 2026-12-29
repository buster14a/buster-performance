// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Expand each checked-in reference answer before any application of picks.
#define main project_sema_main
#include "sema.c"
#undef main

int main(int argc, char** argv)
{
    SemaList list = sema_list_new();
    bool ok = argc == 2 && sema_load_path(argv[1], NULL, &list);
    const uint32_t n = sema_matrix_base(BUSTER_SEMA_MATRICES);
    for (uint32_t i = 0; ok && i < n; ++i)
    {
        const char* both = list.answer[i].bytes;
        const char* at = strstr(both, BUSTER_SEMA_OR);
        const char* gcc = at ? at + strlen(BUSTER_SEMA_OR) : both;
        const int length = (int)(at ? (size_t)(at - both) : strlen(both));
        ok = printf("%u\t%.*s\t%s\n", i, length, both, gcc) >= 0;
    }
    sema_list_free(&list);
    return ok && fflush(stdout) == 0 ? 0 : 1;
}
