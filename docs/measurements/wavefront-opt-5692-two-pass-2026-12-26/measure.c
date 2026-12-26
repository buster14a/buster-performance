// Paired K-LiveDCE runs for #5692. Run inside exclusive.sh, pinned to CPU 2.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int sample(int round, const char* dump, int pad, const char* arm, int n)
{
    char cmd[512];
    const int size = snprintf(cmd, sizeof(cmd), "perf stat -x, -e cycles:u,instructions:u,branch-misses:u -- ./%s-%d --dump %s.wfir --kernel live --iters %d --quiet", arm, pad, dump, n);
    printf("RUN %d %s %d %s %d\n", round, dump, pad, arm, n);
    fflush(stdout);
    return size > 0 && (size_t)size < sizeof(cmd) && system(cmd) == 0;
}

int main(int argc, char** argv)
{
    const char* const data[] = { "raddbg", "sqlite3", "lvm" };
    const int lo[] = { 5, 10, 100 };
    const int hi[] = { 45, 70, 1300 };
    const int order[][3] = {
        { 0, 1, 2 },
        { 2, 1, 0 },
        { 1, 2, 0 },
        { 0, 2, 1 },
        { 2, 0, 1 },
        { 1, 0, 2 }
    };
    int ok = argc == 3 && strspn(argv[1], "abcdefghijklmnopqrstuvwxyz0123456789") == strlen(argv[1]);
    const int rounds = ok ? atoi(argv[2]) : 0;
    const char* const arms[] = { "base", ok ? argv[1] : "", "control" };
    ok = ok && rounds >= 1 && rounds <= 6;
    const time_t start = time(NULL);
    for (int r = 0; r < rounds && ok; r += 1)
    {
        for (int i = 0; i < 3 && ok; i += 1)
        {
            const int d = (i + r) % 3;
            for (int j = 0; j < 3 && ok; j += 1)
            {
                const int pad = ((j + d + r) % 3) * 512;
                for (int a = 0; a < 3 && ok; a += 1)
                {
                    const char* arm = arms[order[(r + 2 * j + d) % 6][a]];
                    const int reverse = (r + j + d) % 2;
                    ok = sample(r, data[d], pad, arm, reverse ? hi[d] : lo[d]) &&
                         sample(r, data[d], pad, arm, reverse ? lo[d] : hi[d]);
                }
            }
        }
        printf("ROUND %d elapsed %ld\n", r, (long)(time(NULL) - start));
    }
    return ok ? 0 : 1;
}
