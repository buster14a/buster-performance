// Untimed loading. Each buffer ends immediately after the final byte.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct Source Source;
struct Source
{
    const char* path;
    uint8_t* bytes;
    unsigned length;
};
static void check(bool ok, const char* why)
{
    if (!ok)
    {
        fprintf(stderr, "%s\n", why);
        exit(1);
    }
}
static Source load(const char* path)
{
    FILE* file = fopen(path, "rb");
    check(file != NULL && !fseek(file, 0, SEEK_END), path);
    long n = ftell(file);
    check(n >= 0 && n < UINT32_MAX - 256 && !fseek(file, 0, SEEK_SET), path);
    uint8_t* bytes = malloc(n ? n : 1);
    check(bytes && fread(bytes, 1, n, file) == (size_t)n && !fclose(file), path);
    return (Source){path, bytes, n};
}
