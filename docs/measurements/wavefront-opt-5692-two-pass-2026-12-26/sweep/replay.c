// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use the measured revision's reader and table printer on this directory's receipts.
#define main wf_bench_cli_main
#include "wf_bench.c"
#undef main

int main(void)
{
    const WfsSettings settings = wfs_settings(".");
    return wfs_print(".", &settings);
}
