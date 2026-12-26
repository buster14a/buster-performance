// Use the original sweep reader on samples already fetched over the Cloud SSH connection.
#define main wf_bench_main
#include "wf_bench.c"
#undef main

int main(int argc, char** argv)
{
    int result = 2;
    if (argc == 2)
    {
        const WfsSettings settings = wfs_settings(wfs_plain(argv[1]));
        result = wfs_print(argv[1], &settings);
    }
    return result;
}
