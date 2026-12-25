// ask DIR...: what the frozen wf_bench --linker says of each row of the comparisons in DIR..., from their raw samples, by its own
// functions: row, holds, rounds, the head's ratio with its interval, both controls, and the verdict after each hold.
// clang -O2 -I buster/tools/wavefront ask.c -o ask -lm
#define main wf_bench_main
#include "wf_bench.c"
#undef main

static void ask_print(const char* what, LinkerInterval interval)
{
    printf(" %s=%.6f,%.6f,%.6f", what, interval.lower, interval.middle, interval.upper);
}

int main(int argc, char** argv)
{
    static const char* const verdicts[4] = { "within", "open", "over", "fault" };
    for (int i = 1; i < argc; i += 1)
    {
        LinkerSettings settings = linker_settings(argv[i]);
        linker_take_inputs(&settings, argv[i]);
        for (uint32_t which = 0u; which < BUSTER_LINKER_ROWS; which += 1u)
        {
            LinkerRow* const row = linker_row(argv[i], &settings, which);
            uint32_t holds = 0u;
            while (holds < BUSTER_LINKER_TRIES && row->ends[holds] > (holds != 0u ? row->ends[holds - 1u] : 0u))
            {
                holds += 1u;
            }
            if (holds != 0u)
            {
                printf("%s %s holds=%u rounds=%u", wfb_base_name(argv[i]), linker_row_name(which), holds, row->rounds);
                ask_print("head", linker_ask(row, LINKER_HEAD));
                ask_print("main_again", linker_ask(row, LINKER_MAIN_AGAIN));
                ask_print("head_again", linker_ask(row, LINKER_HEAD_AGAIN));
                ask_print("ms", linker_ask(row, LINKER_MAIN_TIME));
                const uint32_t all = row->rounds;
                printf(" verdicts=");
                for (uint32_t hold = 0u; hold < holds; hold += 1u)
                {
                    row->rounds = row->ends[hold];
                    printf("%s%s", hold != 0u ? "," : "", row->places == 1u && hold + 1u < holds ? "-" : verdicts[linker_verdict(row)]);
                }
                row->rounds = all;
                printf("\n");
            }
            free(row);
        }
    }
    return 0;
}
