#define OFFLINE 1
#include "pulse.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        exit(1);
    }
    Pulse p;
    if (fread(&p, sizeof(p), 1u, stdin) != 1u || fgetc(stdin) != EOF)
    {
        exit(1);
    }
    const unsigned counts[] = { 1u, 64u, 1984u, 2048u };
    for (unsigned i = 0u; i < 4u; i += 1u)
    {
        const Snap a = p.points[i];
        const Snap b = p.points[i + 1u];
        if (b.enabled <= a.enabled || b.running - a.running < 0.995 * (b.enabled - a.enabled) || b.ns <= a.ns)
        {
            exit(1);
        }
        const double n = counts[i];
        const double uj = p.rapl < 0 ? -1.0 : (b.energy - a.energy) * 1.0e6 / 4294967296.0 / n;
        printf("%s\t%u\t%u\t%u\t%u\t%u\t%.1f\t%.1f\t%.1f\t%.3f\n",
               argv[1], p.warm, p.names, p.relocs, i, counts[i], (b.cycles - a.cycles) / n,
               (b.insns - a.insns) / n, (b.ns - a.ns) / n, uj);
    }
    return 0;
}
