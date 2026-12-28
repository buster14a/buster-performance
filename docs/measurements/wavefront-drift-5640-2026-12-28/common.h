// Input checks shared by the two offline readers. Paths are relative to this record.
#pragma once
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUSTER_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define BUSTER_CHECK(expr) check((expr), #expr, __FILE__, __LINE__)

static char input[512] = "data";
static int row;

static void check(bool ok, const char* expr, const char* file, int line)
{
    if (!ok)
    {
        fprintf(stderr, "%s:%d: %s (%s:%d)\n", input, row, expr, file, line);
        exit(1);
    }
}

static FILE* open_file(const char* path, const char* mode)
{
    FILE* file = fopen(path, mode);
    if (!file)
    {
        perror(path);
        exit(1);
    }
    return file;
}

static FILE* source(const char* path)
{
    BUSTER_CHECK(strlen(path) < sizeof(input));
    strcpy(input, path);
    row = 0;
    return open_file(path, "r");
}

static bool line(FILE* file, char* buffer)
{
    bool more = fgets(buffer, 512, file) != NULL;
    row += 1;
    BUSTER_CHECK(!ferror(file));
    if (more)
    {
        char* end = strchr(buffer, '\n');
        BUSTER_CHECK(end != NULL);
        *end = 0;
    }
    return more;
}

static bool hex_id(const char* text, size_t width)
{
    return strlen(text) == width && strspn(text, "0123456789abcdef") == width;
}

typedef struct Revision Revision;
struct Revision
{
    char id[41];
    int pr;
};

static Revision history[589];

static void read_history(void)
{
    char buf[512];
    FILE* f = source("main.tsv");
    for (size_t i = 0; i < BUSTER_COUNT(history); i += 1)
    {
        Revision* r = &history[i];
        BUSTER_CHECK(line(f, buf) && sscanf(buf, "%40s #%d", r->id, &r->pr) == 2 && hex_id(r->id, 40));
    }
    BUSTER_CHECK(!line(f, buf));
    fclose(f);
}

static int revision(const char* id)
{
    int match = -1;
    BUSTER_CHECK(strlen(id) >= 7 && hex_id(id, strlen(id)));
    for (size_t i = 0; i < BUSTER_COUNT(history); i += 1)
    {
        if (strncmp(id, history[i].id, strlen(id)) == 0)
        {
            BUSTER_CHECK(match == -1);
            match = (int)i;
        }
    }
    BUSTER_CHECK(match >= 0);
    return match;
}

static void finish(FILE* out)
{
    BUSTER_CHECK(!ferror(out) && fclose(out) == 0);
}
