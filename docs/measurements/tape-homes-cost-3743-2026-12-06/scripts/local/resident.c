// resident PID OUT: at a stopped process's exit, each mapping's present pages (pagemap), as runs of page offsets.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
int main(int argc, char** argv)
{
    char path[64];
    snprintf(path, sizeof path, "/proc/%s/maps", argv[1]);
    FILE* maps = fopen(path, "r");
    snprintf(path, sizeof path, "/proc/%s/pagemap", argv[1]);
    int pm = open(path, O_RDONLY);
    FILE* out = fopen(argv[2], "w");
    char line[512];
    static uint64_t buf[1 << 16];
    while (fgets(line, sizeof line, maps))
    {
        uint64_t lo, hi;
        char perms[8], name[256] = "[anon]";
        unsigned long off; char dev[16]; unsigned long ino;
        int k = sscanf(line, "%lx-%lx %7s %lx %15s %lu %255s", &lo, &hi, perms, &off, dev, &ino, name);
        (void)k;
        char* base = strrchr(name, '/');
        uint64_t n = (hi - lo) >> 12, present = 0;
        fprintf(out, "%lx-%lx %s %s pages=%lu", lo, hi, perms, base ? base + 1 : name, n);
        int64_t run_start = -1;
        uint64_t last = 0;
        char runs[1 << 16]; size_t rl = 0; runs[0] = 0;
        for (uint64_t s = 0; s < n; s += 1 << 16)
        {
            uint64_t cnt = n - s < (1 << 16) ? n - s : (1 << 16);
            ssize_t got = pread(pm, buf, cnt * 8, (off_t)(((lo >> 12) + s) * 8));
            for (uint64_t i = 0; i < (uint64_t)got / 8; i++)
            {
                if (buf[i] >> 63)
                {
                    uint64_t p = s + i;
                    present++;
                    if (run_start >= 0 && p == last + 1) { last = p; }
                    else
                    {
                        if (run_start >= 0 && rl < sizeof runs - 64) rl += snprintf(runs + rl, sizeof runs - rl, " %ld-%lu", run_start, last);
                        run_start = (int64_t)p; last = p;
                    }
                }
            }
        }
        if (run_start >= 0 && rl < sizeof runs - 64) rl += snprintf(runs + rl, sizeof runs - rl, " %ld-%lu", run_start, last);
        fprintf(out, " present=%lu%s\n", present, runs);
    }
    fclose(out);
    return 0;
}
