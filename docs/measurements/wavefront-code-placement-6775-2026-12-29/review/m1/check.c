#define main bench_main
#include "tree/src/buster/tools/dev/bench.c"
#undef main
int main(int argc, char** argv)
{
    if (argc != 2)
        return bench_main(argc, argv);
    const char* directory = argv[1];
    WfsFlags flags = wfs_flags(directory, "head", WFS_DRIVER_CC);
    WfsFlags base = wfs_flags(directory, "base", WFS_DRIVER_CC);
    wfs_prepare_dbg(directory, &base, &flags);
    char* commands[BUSTER_WFS_PADS + 2];
    for (unsigned p = 0; p < BUSTER_WFS_PADS; ++p)
        commands[p] = wfs_driver(directory, "head", WFS_DRIVER_CC, &flags, wfs_pads[p], "buster-cc", true);
    for (unsigned p = 0; p < 2; ++p)
        commands[BUSTER_WFS_PADS + p] = wfs_driver(directory, "base", WFS_DRIVER_CC, &base, wfs_pads[p], "buster-cc", false);
    wfs_expect(wfs_commands(commands, BUSTER_WFS_PADS + 2) ? 0 : 1, "joint drivers");
    builds_cold_text(directory, &flags);
    return 0;
}
