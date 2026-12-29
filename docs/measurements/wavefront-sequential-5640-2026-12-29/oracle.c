// Optional independent comparison with the actual pinned reader. Never invoke its CLI.
#define main unused_cli
#include "bench.c"
#undef main
int main(int argc, char **argv)
{
    int status = 0;
    for (int i = 1; i < argc; ++i)
    {
        const WfsSettings s = wfs_settings(argv[i]);
        if (wfs_next(argv[i], &s, 0).left)
        {
            status = 1;
        }
        for (int p = 0; p < 8; ++p)
        {
            for (unsigned c = 0; c < s.corpus_count; ++c)
            {
                WfsCell cell = { .pad = p, .corpus = c };
                WfsRatio r = wfs_ratio(argv[i], &s, cell);
                printf("%s %s %d %.10f\n", s.identity, wfs_name(&s, cell), r.rounds, r.ratio);
                if (r.ratio > BUSTER_WFS_LIMIT)
                {
                    cell.again = true;
                    r = wfs_ratio(argv[i], &s, cell);
                    printf("%s %s %d %.10f\n", s.identity, wfs_name(&s, cell), r.rounds, r.ratio);
                }
            }
        }
    }
    return status;
}
