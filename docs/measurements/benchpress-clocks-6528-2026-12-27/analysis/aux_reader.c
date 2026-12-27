// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Offline reader for one local --linker or --build-times report directory.
// Prints only the production local report on stdout, then one
// `L|T<TAB>manifest<TAB>status` record on stderr when the report returns.

#define main wfb_bench_unity_main
#include "bench.c"
#undef main

int main(int argc, char** argv)
{
    int result = 2;
    if (argc == 3 && (strcmp(argv[1], "L") == 0 || strcmp(argv[1], "T") == 0))
    {
        const char* const directory = wfs_plain(argv[2]);
        const char* identity = NULL;
        if (argv[1][0] == 'L')
        {
            LinkerSettings settings = linker_settings(directory);
            linker_take_inputs(&settings, directory);
            identity = settings.identity;
            result = linker_print(directory, &settings);
        }
        else
        {
            TimesSettings settings = times_settings(directory);
            times_take_tools(&settings, directory);
            identity = settings.identity;
            result = times_print(directory, &settings);
        }
        if (ferror(stdout) || fflush(stdout))
        {
            result = 2;
        }
        fprintf(stderr, "%c\t%s\t%d\n", argv[1][0], identity, result);
    }
    return result;
}
