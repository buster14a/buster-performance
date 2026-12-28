// What the pause before each link does to the scatter: pause BUILDS INPUTS SECONDS ROW...
//
// Modes, by turns in the same hold: 0 sleeps as wf_bench --linker does (4 or 8 ms), 1 goes on at once, 2 sleeps 1 ms, 3 keeps this
// process' core busy for 1 ms. A block has one round that doesn't count and then the tool's block of rounds (or 4), from fresh copies.
// Everything else is the tool's own: four arms at four places, a new order in each round, the output files by turns.
// Prints a line for each round: row, mode, block, round, seconds of the round, and the logs of the four arms' times.
#define main wf_bench_main
#include "bench.c"
#undef main
enum { MODES = 4 };
static void before(int mode, int milliseconds)
{
    if (mode == 0) linker_pause(milliseconds);
    if (mode == 2) linker_pause(1);
    const uint64_t until = wfb_now_ns() + 1000000u;
    while (mode == 3 && wfb_now_ns() < until) { }
}
int main(int argc, char** argv)
{
    const char* here = wfb_corpora_ask(wfb_text("cd '%s' && pwd -P", argv[1])); const char* inputs = argv[2]; const double seconds = atof(argv[3]);
    cpu_set_t all; if (argc < 5 || !linker_cpus(&all) || chdir(inputs) != 0) return 2;
    uint64_t random = wfb_now_ns(); char** const environment = linker_environment(NULL);
    LinkerSettings settings = { .identity = "pause" }; const char* room = linker_room(&settings); bool good = true;
    for (int a = 4; good && a < argc; a += 1)
    {
        uint32_t row = 0; while (row < BUSTER_LINKER_LINKS && strcmp(linker_row_name(row), argv[a]) != 0) row += 1;
        if (row == BUSTER_LINKER_LINKS) return 2;
        const LinkerInput* input = &linker_inputs[row / 2]; const WfbWords line = linker_line(inputs, input->name); const bool one = row % 2 == 1;
        char* copies[BUSTER_LINKER_RUNS]; WfbWords commands[BUSTER_LINKER_RUNS]; size_t outputs[BUSTER_LINKER_RUNS]; char* files[BUSTER_LINKER_FILES];
        for (uint32_t run = 0; run < BUSTER_LINKER_RUNS; run += 1) { copies[run] = wfb_text("%s/buster-ld-%02u", room, run); commands[run] = linker_command(copies[run], &line, one ? "--lanes=1" : NULL, &outputs[run]); }
        for (uint32_t i = 0; i < BUSTER_LINKER_FILES; i += 1) files[i] = wfb_text("%s/output-%u", room, i);
        const int rounds = input->block > 4 ? (int)input->block : 4; const uint64_t start = wfb_now_ns();
        for (int block = 0; good && 1e-9 * (double)(wfb_now_ns() - start) < seconds; block += 1)
        {
            uint32_t modes[MODES]; linker_shuffle(modes, MODES, &random);
            for (int m = 0; good && m < MODES; m += 1)
            {
                good = linker_copies(here, copies, &random);
                for (int round = -1; good && round < rounds; round += 1)
                {
                    uint32_t order[BUSTER_LINKER_RUNS]; linker_shuffle(order, BUSTER_LINKER_RUNS, &random); double logs[4] = { 0 }; const uint64_t begin = wfb_now_ns();
                    for (uint32_t slot = 0; good && slot < BUSTER_LINKER_RUNS; slot += 1)
                    {
                        const uint32_t run = order[slot]; commands[run].items[outputs[run]] = files[slot % BUSTER_LINKER_FILES];
                        before((int)modes[m], input->pause_ms);
                        const uint64_t wall = linker_link(commands[run].items, environment, &all, one, NULL); good = wall != 0; logs[run / 4] += good ? log((double)wall) / 4 : 0;
                    }
                    if (good && round >= 0) printf("%s %u %d %d %.6f %.6f %.6f %.6f %.6f\n", argv[a], modes[m], block, round, 1e-9 * (double)(wfb_now_ns() - begin), logs[0], logs[1], logs[2], logs[3]);
                }
            }
        }
    }
    (void)linker_pin(&all); (void)wfs_shell("rm -rf '%s'", room);
    return good ? 0 : 1;
}
