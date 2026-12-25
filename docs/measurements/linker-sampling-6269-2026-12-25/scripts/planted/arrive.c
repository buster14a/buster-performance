// arrive DIR SECONDS ROW NS NS [ROW NS NS]...: how much of a delay at the end reaches the caller, of links and of relinks. DIR is a
// comparison of wf_bench --linker with its inputs, and DIR/arrive/buster-ld a linker with delay.c. A round has one without a delay and
// one with each of the two, in random order, by the functions of the tool. Links run from a copy of the executable that is made anew
// every ten rounds, and a daemon serves twenty rounds. A line for each: row, round, setting, nanoseconds from the place of the delay to
// the caller's answer, and nanoseconds in all.
#define main wf_bench_main
#include "wf_bench.c"
#undef main
#include <sys/mman.h>
static volatile unsigned long* arrive_words;
static const char* const arrive_path = "/dev/shm/arrive-words";
static bool arrive_print(const char* row, int round, uint32_t setting, uint32_t which, uint64_t wall_ns)
{
    const uint64_t end = wfb_now_ns();
    if (round >= 0)
    {
        printf("%s %d %u %llu %llu\n", row, round, setting, (unsigned long long)(end - arrive_words[2u + which]), (unsigned long long)wall_ns);
    }
    return wall_ns != 0u;
}
static bool arrive_links(const char* here, const char* inputs, const LinkerSettings* settings, uint32_t which, const unsigned long delays[3], uint64_t end, uint64_t* random)
{
    const LinkerInput* const input = &linker_inputs[which / 2u];
    const WfbWords line = linker_line(inputs, input->name);
    const char* const room = linker_room(settings);
    size_t output = 0u;
    char* const copy = wfb_text("%s/buster-ld", room);
    WfbWords command = linker_command(copy, &line, which % 2u == 1u ? "--lanes=1" : NULL, &output);
    cpu_set_t all;
    bool good = linker_cpus(&all);
    for (int round = -2; good && wfb_now_ns() < end; round += 1)
    {
        if (round == -2 || round % 10 == 0)
        {
            (void)unlink(copy);
            good = wfb_copy_file(wfb_text("%s/arrive/buster-ld", here), copy);
        }
        uint32_t order[3];
        linker_shuffle(order, 3u, random);
        for (uint32_t slot = 0u; good && slot < 3u; slot += 1u)
        {
            command.items[output] = wfb_text("%s/output-%u", room, slot);
            arrive_words[0] = delays[order[slot]];
            linker_pause(input->pause_ms);
            const uint64_t wall_ns = linker_link(command.items, environ, &all, which % 2u == 1u, NULL);
            good = arrive_print(linker_row_name(which), round, order[slot], 0u, wall_ns);
        }
    }
    arrive_words[0] = 0ul;
    (void)linker_pin(&all);
    (void)wfs_shell("rm -rf '%s'", room);
    return good;
}
static bool arrive_relinks(const char* here, const char* inputs, const LinkerSettings* settings, uint32_t which, const unsigned long delays[3], uint64_t end, uint64_t* random)
{
    const LinkerEdit* const edit = linker_row_edit(which);
    const WfbWords line = linker_line(inputs, linker_row_input(which));
    LinkerRelink relink = { .here = wfb_text("%s/arrive", here), .room = linker_room(settings), .line = &line, .grown = false };
    LinkerStrings strings = linker_all_strings(inputs, &line);
    cpu_set_t all;
    bool good = linker_cpus(&all) && linker_edit(inputs, &line, &strings, edit->name, 0u, wfb_text("%s/versions", relink.room), &relink.where, &relink.string) &&
                linker_object(wfb_text("%s/versions/a.o", relink.room), &relink.versions[0]) && linker_object(wfb_text("%s/versions/b.o", relink.room), &relink.versions[1]);
    uint32_t direction = 1u;
    for (int round = 0; good && wfb_now_ns() < end;)
    {
        LinkerDaemon daemons[BUSTER_LINKER_ARMS] = { 0 };
        LinkerDaemon* const daemon = &daemons[0];
        good = linker_daemon_start(daemon, &relink, 0u, 0u, 0u) && linker_daemon_edit(daemon, &relink.versions[0]) &&
               linker_link(daemon->command.items, daemon->environment, &all, false, NULL) != 0u;
        for (int turn = 0; good && turn < 21 && wfb_now_ns() < end; turn += 1)
        {
            uint32_t order[3];
            linker_shuffle(order, 3u, random);
            for (uint32_t slot = 0u; good && slot < 3u; slot += 1u)
            {
                good = linker_daemon_edit(daemon, &relink.versions[direction]) && linker_daemon_warm(daemon, &all);
                direction = 1u - direction;
                arrive_words[1] = delays[order[slot]];
                const uint64_t wall_ns = good ? linker_link(daemon->command.items, daemon->environment, &all, false, daemon->log) : 0u;
                arrive_words[1] = 0ul;
                good = arrive_print(linker_row_name(which), turn != 0 ? round : -1, order[slot], 1u, wall_ns);
            }
            round += turn != 0 ? 1 : 0;
        }
        linker_daemons_stop(daemons);
    }
    (void)wfs_shell("rm -rf '%s'", relink.room);
    return good;
}
int main(int argc, char** argv)
{
    if (argc < 6 || argc % 3 != 0)
    {
        return 2;
    }
    const char* const here = wfb_corpora_ask(wfb_text("cd '%s' && pwd -P", argv[1]));
    const char* const inputs = linker_inputs_directory(here);
    const LinkerSettings settings = linker_settings(argv[1]);
    const int file = open(arrive_path, O_RDWR | O_CREAT | O_TRUNC, 0600);
    arrive_words = ftruncate(file, 4096) == 0 ? mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_POPULATE, file, 0) : MAP_FAILED;
    setenv("ARRIVE_WORDS", arrive_path, 1);
    // linker_daemon_start takes a build from an arm's directory.
    bool good = arrive_words != MAP_FAILED && chdir(inputs) == 0 && wfs_shell("mkdir -p '%s/arrive/base/p0' && cp '%s/arrive/buster-ld' '%s/arrive/base/p0/buster-ld'", here, here, here) == 0;
    uint64_t random = wfb_now_ns();
    for (int i = 3; good && i < argc; i += 3)
    {
        uint32_t which = 0u;
        while (which < BUSTER_LINKER_ROWS && strcmp(linker_row_name(which), argv[i]) != 0)
        {
            which += 1u;
        }
        const unsigned long delays[3] = { 0ul, strtoul(argv[i + 1], NULL, 10), strtoul(argv[i + 2], NULL, 10) };
        const uint64_t end = wfb_now_ns() + strtoul(argv[2], NULL, 10) * UINT64_C(1000000000);
        good = which < BUSTER_LINKER_ROWS && (linker_is_relink(which) ? arrive_relinks : arrive_links)(here, inputs, &settings, which, delays, end, &random);
    }
    (void)unlink(arrive_path);
    return good ? 0 : 1;
}
