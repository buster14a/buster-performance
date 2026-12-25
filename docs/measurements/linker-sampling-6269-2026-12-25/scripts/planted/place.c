// place DIR ONLY SPIN: makes a comparison with a planted delay from the built trees of an equal one that DIR is a copy of, with the
// functions of the frozen wf_bench itself.
#define main wf_bench_main
#include "wf_bench.c"
#undef main

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        return 2;
    }
    const char* const directory = argv[1];
    const LinkerSettings settings = linker_settings(directory);
    linker_build_places(directory, wfs_sides[0], argv[3], false);
    linker_build_places(directory, wfs_sides[1], argv[3], true);
    wfs_expect(wfs_shell("cd '%s' && { echo '%s %s %s' && %s; } > manifest", directory, argv[2], settings.base, settings.head, linker_hashes), "writing the manifest");
    return 0;
}
