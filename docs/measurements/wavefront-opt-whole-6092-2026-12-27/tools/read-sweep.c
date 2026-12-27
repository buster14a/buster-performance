// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read only published raw/ and manifest. The ordinary report command also
// fetches live data, which would replace the record we want to check.
#define main archived_bench_entry
#include "wf_bench.c"
#undef main

int main(int argc, char** argv)
{
    int status = 2;
    if (argc == 2)
    {
        const WfsSettings settings = wfs_settings(wfs_plain(argv[1]));
        if (settings.corpus_count > 0u && settings.corpus_count <= BUSTER_WFS_CORPORA)
        {
            status = wfs_print(argv[1], &settings);
        }
    }
    return status;
}
