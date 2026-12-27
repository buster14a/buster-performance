// Join the two raddbg runs in acquisition order. Keep the large observation in pair 9.
// Both batches used the stock driver, alternating base first and head first across batches.
#define main all_stages_main
#include "summarize.c"
#undef main

static double middle(double* data, int count)
{
    qsort(data, count, sizeof(double), order);
    return 0.5 * (data[(count - 1) / 2] + data[count / 2]);
}

static void report(const Stage* a, const Stage* b, const char* group, int first, int step, int end)
{
    for (int j = 0; j < FIELDS; j++)
    {
        double base[24], head[24], delta[24];
        int n = 0, down = 0;
        double total = 0;
        for (int i = first; i < end; i += step)
        {
            base[n] = a[i].values[j];
            head[n] = b[i].values[j];
            delta[n] = head[n] - base[n];
            total += delta[n];
            down += delta[n] < 0;
            n++;
        }
        double center = middle(delta, n);
        printf("%s\t%s\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%d/%d\n", group, fields[j], middle(base, n), middle(head, n),
               center, total / n, delta[0], delta[n / 4], delta[3 * n / 4], delta[n - 1], down, n);
    }
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    Stage base[24], head[24];
    for (int i = 0; i < 24; i++)
    {
        const char* dir = i < 9 ? argv[1] : argv[2];
        int pair = i < 9 ? i : i - 9;
        base[i] = read_stage(dir, "raddbg", "base", pair, "ELF_WRITE");
        head[i] = read_stage(dir, "raddbg", "head", pair, "ELF_WRITE");
    }
    puts("group\tfield\tmedian_base\tmedian_head\tpaired_median\tpaired_mean\tminimum_delta\tq1\tq3\tmaximum_delta\tlower_in");
    report(base, head, "first", 0, 1, 9);
    report(base, head, "confirmation", 9, 1, 24);
    report(base, head, "all", 0, 1, 24);
    report(base, head, "base_first", 0, 2, 24);
    report(base, head, "head_first", 1, 2, 24);
    return 0;
}
