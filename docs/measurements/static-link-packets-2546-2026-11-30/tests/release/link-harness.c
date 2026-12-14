// Temporary local dispatcher for the repository's existing linker unity units and benchmarks.
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "buster/compiler/string8.h"
#define BUSTER_UNIT_DRIVER 0
#define BUSTER_UNIT_CHECKER 9
#define BUSTER_UNIT BUSTER_UNIT_DRIVER
#define BUSTER_ARRAY_LENGTH(x) (sizeof(x) / sizeof((x)[0]))
#include "buster/compiler/test_paths.h"
#include "buster/compiler/lane.c"
#include "buster/compiler/x86_64_encoder.c"

int main_unit_link(int argc, char** argv, bool* found);
int main_unit_executable(int argc, char** argv, bool* found);
int main_unit_dynamic(int argc, char** argv, bool* found);
int run_snapshot_benchmark(int argc, char** argv);
int run_bind_benchmark(int argc, char** argv);
int run_link_benchmark(int argc, char** argv);

int main(int argc, char** argv)
{
    arena_page_policy(getenv("BUSTER_HUGE_PAGES"));
    bool found = false;
    int result = 1;
    if (argc > 1 && strcmp(argv[1], "benchmark-snapshot") == 0)
    {
        found = true;
        result = run_snapshot_benchmark(argc - 1, argv + 1);
    }
    else if (argc > 1 && strcmp(argv[1], "benchmark-bind") == 0)
    {
        found = true;
        result = run_bind_benchmark(argc - 1, argv + 1);
    }
    else if (argc > 1 && strcmp(argv[1], "benchmark-link") == 0)
    {
        found = true;
        result = run_link_benchmark(argc - 1, argv + 1);
    }
    if (!found)
    {
        result = main_unit_link(argc, argv, &found);
    }
    if (!found)
    {
        result = main_unit_executable(argc, argv, &found);
    }
    if (!found)
    {
        result = main_unit_dynamic(argc, argv, &found);
    }
    if (!found)
    {
        fputs("unsupported linker harness command\n", stderr);
        result = 1;
    }
    return result;
}
