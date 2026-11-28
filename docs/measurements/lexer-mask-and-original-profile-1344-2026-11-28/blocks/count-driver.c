#define run_c_lexer_benchmark unused_benchmark_driver
#include "buster/compiler/c_lexer_benchmark.c"
extern int64_t historical_tokenize(const uint8_t*, uint64_t, uint8_t*, uint32_t*, uint32_t*, uint32_t);
int main(int argc, char** argv)
{
    CorpusLoader loader = {0};
    if (argc != 2 || !arena_initialize(&loader.memory, BUSTER_BENCHMARK_MEMORY_RESERVE) ||
        !arena_initialize(&loader.sources, BUSTER_BENCHMARK_SOURCES_RESERVE) ||
        !add_path(&loader, (String8){.pointer=argv[1], .length=strlen(argv[1])})) return 1;
    TokenArrays arrays=allocate_token_arrays(&loader.memory, loader.max_length);
    if (!arrays.kinds) return 2;
    uint64_t files=loader.sources.position/sizeof(Source), tokens=0, digest=14695981039346656037ull;
    Source* sources=(Source*)loader.sources.base;
    for (uint64_t i=0; i<files; i++) {
        String8 file=sources[i].bytes;
        int64_t n=historical_tokenize((const uint8_t*)file.pointer,file.length,arrays.kinds,arrays.starts,arrays.ends,0);
        if (n<0) return 3;
        tokens+=(uint64_t)n;
        for (int64_t j=0;j<n;j++) {
            digest=(digest^arrays.kinds[j])*1099511628211ull;
            digest=(digest^arrays.starts[j])*1099511628211ull;
            digest=(digest^arrays.ends[j])*1099511628211ull;
        }
    }
    printf("%llu files %llu bytes %llu tokens %016llx\n",(unsigned long long)files,(unsigned long long)loader.total_bytes,(unsigned long long)tokens,(unsigned long long)digest);
    return 0;
}
