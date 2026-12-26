int printf(const char*, ...);
// An interpreter that hands its label table out on a first call, for threaded code.
static void* const* table;
__attribute__((noinline)) static int run(void* const* code)
{
    static void* const labels[] = { &&one, &&two, &&stop };
    int n = 0;
    if (code == 0)
    {
        table = labels;
        return 0;
    }
    goto **code++;
one:
    n += 1;
    goto **code++;
two:
    n += 2;
    goto **code++;
stop:
    return n;
}
__attribute__((noinline)) static int fill(int k)
{
    volatile long a[32];
    for (int i = 0; i < 32; i += 1)
    {
        a[i] = k + i;
    }
    return (int)a[k & 31];
}
int main(void)
{
    run(0);
    int used = fill(3);
    void* code[4] = { table[0], table[1], table[1], table[2] };
    printf("%d %d\n", run(code), used);
    return 0;
}
