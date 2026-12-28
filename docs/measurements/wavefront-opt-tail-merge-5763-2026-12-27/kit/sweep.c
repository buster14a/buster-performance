// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use wf_bench's own reader with a saved results directory in place of its SSH fetch.
#define main unused_wf_bench_main
#include <buster/tools/dev/bench.c>
#undef main

int main(int argc, char** argv)
{
    int result = 2;
    if (argc != 2)
    {
        fprintf(stderr, "usage: %s SWEEP\n", argv[0]);
    }
    else
    {
        const char* directory = wfs_plain(argv[1]);
        const WfsSettings settings = wfs_settings(directory);
        result = wfs_print(wfb_text("%s/results", directory), &settings);
        if (result != 3)
        {
            wfs_print_revisions(directory, settings.identity);
            wfs_print_evidence(directory, wfs_driver_names[wfs_driver_of(&settings)]);
        }
    }
    return result;
}
