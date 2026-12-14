#define run_c_lexer_benchmark unused_benchmark_driver
#include "buster/compiler/c_lexer_benchmark.c"
extern int64_t historical_tokenize(const uint8_t*, uint64_t, uint8_t*, uint32_t*, uint32_t*, uint32_t);

static bool control_event(int control, int acknowledgment, const char* command)
{
    char reply[16] = {0};
    size_t length = strlen(command);
    return write(control, command, length) == (ssize_t)length &&
           read(acknowledgment, reply, sizeof(reply)) >= 3 && memcmp(reply, "ack", 3) == 0;
}

int main(int argc, char** argv)
{
    if (argc != 4) return 1;
    CorpusLoader loader = {0};
    if (!arena_initialize(&loader.memory, BUSTER_BENCHMARK_MEMORY_RESERVE) ||
        !arena_initialize(&loader.sources, BUSTER_BENCHMARK_SOURCES_RESERVE) ||
        !add_path(&loader, (String8){.pointer = argv[1], .length = strlen(argv[1])})) return 2;
    Corpus corpus = {.sources = (const Source*)loader.sources.base, .count = loader.sources.position / sizeof(Source),
                     .max_length = loader.max_length, .total_bytes = loader.total_bytes};
    TokenArrays arrays = allocate_token_arrays(&loader.memory, corpus.max_length);
    if (!arrays.kinds || corpus.count != 786 || corpus.total_bytes != 41529578) return 3;
    int control = open(argv[2], O_WRONLY);
    int ack = open(argv[3], O_RDONLY);
    if (control < 0 || ack < 0) return 4;
    for (int pass = 0; pass <= 10; pass++) {
        if (pass == 1 && !control_event(control, ack, "enable\n")) return 5;
        uint64_t tokens = 0;
        for (uint64_t i = 0; i < corpus.count; i++) {
            String8 file = corpus.sources[i].bytes;
            int64_t count = historical_tokenize((const uint8_t*)file.pointer, file.length, arrays.kinds, arrays.starts, arrays.ends, 0);
            if (count < 0) return 6;
            tokens += (uint64_t)count;
        }
        if (tokens != 5795124) return 7;
    }
    if (!control_event(control, ack, "disable\n")) return 8;
    printf("786 files, 41529578 bytes, 5795124 tokens per pass, 10 measured passes\n");
    return 0;
}
