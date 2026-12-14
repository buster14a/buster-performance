#include "zstd.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Buffer { unsigned char *data; size_t size; };

static struct Buffer read_file(const char *name)
{
    struct Buffer b = {0};
    FILE *file = fopen(name, "rb");
    if (!file || fseek(file, 0, SEEK_END)) { exit(2); }
    long length = ftell(file);
    if (length < 1 || fseek(file, 0, SEEK_SET)) { exit(2); }
    b.size = (size_t)length;
    b.data = malloc(b.size);
    if (!b.data || fread(b.data, 1, b.size, file) != b.size || fclose(file)) { exit(2); }
    return b;
}

int main(int argc, char **argv)
{
    if (argc != 4 || ZSTD_versionNumber() != 10507) { return 2; }
    struct Buffer source = read_file(argv[2]);
    size_t bound = ZSTD_compressBound(source.size);
    unsigned char *result = malloc(bound);
    if (!result) { return 2; }
    if (!strcmp(argv[1], "make")) {
        size_t n = ZSTD_compress(result, bound, source.data, source.size, 3);
        if (ZSTD_isError(n)) { return 1; }
        FILE *out = fopen(argv[3], "wb");
        if (!out || fwrite(result, 1, n, out) != n || fclose(out)) { return 2; }
    } else {
        struct Buffer frame = read_file(argv[3]);
        if (!strcmp(argv[1], "compress")) {
            size_t n = ZSTD_compress(result, bound, source.data, source.size, 3);
            if (ZSTD_isError(n) || n != frame.size || memcmp(frame.data, result, n)) { return 1; }
        } else if (!strcmp(argv[1], "decompress")) {
            if (ZSTD_getFrameContentSize(frame.data, frame.size) != source.size) { return 1; }
            size_t n = ZSTD_decompress(result, bound, frame.data, frame.size);
            if (ZSTD_isError(n) || n != source.size || memcmp(result, source.data, n)) { return 1; }
        } else { return 2; }
        printf("%s %zu source bytes, %zu frame bytes verified\n", argv[1], source.size, frame.size);
        free(frame.data);
    }
    free(result);
    free(source.data);
    return 0;
}
