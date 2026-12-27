// Read the three 7-repetition averages in the fourth experiment. No production timings here.
#define main all_stages_main
#include "summarize.c"
#undef main

static double median(double* a)
{
    qsort(a, 3, sizeof(double), order);
    return a[1];
}

int main(int argc, char** argv)
{
    assert(argc >= 4);
    const char* phases[] = { "FOLD", "SYMBOLS", "TEXT", "DATA" };
    puts("arm\tfold_K\tnames_K\trelas_K\tall_K\tfold_BE_K\tnames_BE_K\trelas_BE_K\tall_BE_K\tinsns_K\tbmiss_K");
    for (int i = 3; i < argc; i++)
    {
        double totals[10][3] = { 0 };
        for (int p = 0; p < 4; p++)
        {
            for (int j = 0; j < 3; j++)
            {
                Stage s = read_stage(argv[1], argv[2], argv[i], j, phases[p]);
                int group = p < 2 ? p : 2;
                totals[group][j] += 1000 * s.values[0];
                totals[3][j] += 1000 * s.values[0];
                totals[group + 4][j] += 1000 * s.values[8];
                totals[7][j] += 1000 * s.values[8];
                totals[8][j] += 1000 * s.values[1];
                totals[9][j] += s.values[4];
            }
        }
        printf("%s", argv[i]);
        for (int j = 0; j < 10; j++)
        {
            printf("\t%.2f", median(totals[j]));
        }
        putchar('\n');
    }
    return 0;
}
