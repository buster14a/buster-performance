// absorb DIR ROW SECONDS: how much of a delay in the daemon its client sees, by where it stands. DIR is a comparison of wf_bench
// --linker with its inputs, and DIR/absorb/p0/buster-ld a linker with delay.c. One daemon relinks with all settings in random order, by
// the functions of the frozen tool. A line for each relink: daemon, setting, direction, nanoseconds, whether it was patched.
#define main wf_bench_main
#include "wf_bench.c"
#include <sys/mman.h>
#undef main
static const unsigned long absorb_settings[7][2] = { { 0, 0 }, { 4600, 0 }, { 0, 4600 }, { 10000, 0 }, { 0, 10000 }, { 50000, 0 }, { 0, 50000 } };
int main(int argc, char** argv)
{
    if (argc != 4)
    {
        return 2;
    }
    const char* const here = wfb_corpora_ask(wfb_text("cd '%s' && pwd -P", argv[1]));
    const char* const inputs = linker_inputs_directory(here);
    const LinkerSettings settings = linker_settings(argv[1]);
    uint32_t which = 0u;
    while (which < BUSTER_LINKER_ROWS && strcmp(linker_row_name(which), argv[2]) != 0)
    {
        which += 1u;
    }
    const LinkerEdit* const edit = linker_row_edit(which);
    const WfbWords line = linker_line(inputs, linker_row_input(which));
    LinkerRelink relink = { .here = wfb_text("%s/absorb", here), .room = linker_room(&settings), .line = &line, .grown = false };
    wfs_expect(wfs_shell("mkdir -p '%s/absorb/base' && ln -sfn ../p0 '%s/absorb/base/p0'", here, here), "naming the build");
    const char* const path = "/dev/shm/absorb-words";
    const int file = open(path, O_RDWR | O_CREAT | O_TRUNC, 0600);
    volatile unsigned long* const words = ftruncate(file, 4096) == 0 ? mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_POPULATE, file, 0) : MAP_FAILED;
    bool good = chdir(inputs) == 0 && words != MAP_FAILED;
    LinkerStrings strings = linker_all_strings(inputs, &line);
    cpu_set_t all;
    good = good && linker_cpus(&all) && linker_edit(inputs, &line, &strings, edit->name, 0u, wfb_text("%s/versions", relink.room), &relink.where) &&
           linker_object(wfb_text("%s/versions/a.o", relink.room), &relink.versions[0]) && linker_object(wfb_text("%s/versions/b.o", relink.room), &relink.versions[1]);
    uint64_t random = wfb_now_ns();
    const uint64_t end = wfb_now_ns() + strtoul(argv[3], NULL, 10) * UINT64_C(1000000000);
    for (uint32_t number = 0u; good && wfb_now_ns() < end; number += 1u)
    {
        LinkerDaemon daemons[BUSTER_LINKER_ARMS] = { 0 };
        LinkerDaemon* const daemon = &daemons[0];
        words[0] = words[1] = 0ul;
        setenv("ABSORB_WORDS", path, 1);
        good = linker_daemon_start(daemon, &relink, 0u, 0u);
        unsetenv("ABSORB_WORDS");
        good = good && linker_daemon_edit(daemon, &relink.versions[0]) && linker_link(daemon->command.items, daemon->environment, &all, false, NULL) != 0u;
        uint32_t direction = 1u;
        for (uint32_t turn = 0u; good && turn < 40u; turn += 1u)
        {
            uint32_t order[7];
            linker_shuffle(order, 7u, &random);
            for (uint32_t slot = 0u; good && slot < 7u; slot += 1u)
            {
                bool patched = false;
                good = linker_daemon_edit(daemon, &relink.versions[direction]) && linker_daemon_warm(daemon, &all);
                words[0] = absorb_settings[order[slot]][0];
                words[1] = absorb_settings[order[slot]][1];
                const uint64_t wall_ns = good ? linker_link(daemon->command.items, daemon->environment, &all, false, daemon->log) : 0u;
                words[0] = words[1] = 0ul;
                good = wall_ns != 0u && linker_daemon_patched(daemon, &patched);
                if (turn != 0u)
                {
                    printf("%u %u %u %llu %u\n", number, order[slot], direction, (unsigned long long)wall_ns, patched ? 1u : 0u);
                }
                direction = 1u - direction;
            }
        }
        linker_daemons_stop(daemons);
    }
    (void)unlink(path);
    (void)wfs_shell("rm -rf '%s'", relink.room);
    return good ? 0 : 1;
}
