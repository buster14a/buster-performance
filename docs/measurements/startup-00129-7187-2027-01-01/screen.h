// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Shared constants and file checks for this one disposable campaign.
#pragma once

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    BUSTER_ARMS = 5,
    BUSTER_COPIES = 4,
    BUSTER_REPEATS = 28,
    BUSTER_SOURCES = 220,
    BUSTER_PADS = 8,
    BUSTER_STEP = 528,
    BUSTER_HEX = 65,
    BUSTER_PATH = 256,
    BUSTER_LINE = 1024,
};

static const char* const names[] = { "t4p", "t4s", "t5p", "t6s", "t5s" };

typedef struct Group Group;
struct Group
{
    const char* list;
    int pad;
    int count;
    int first;
    int last;
};

static const char* image_digest_file(int arm)
{
    return arm < 2 ? "build/frozen.sha256" : arm == 3 ? "build/layout.sha256" : "build/trial.sha256";
}

static const Group focus[] = {
    { "first-1584", 1584, 2, 129, 176 },
    { "first-3168", 3168, 1, 168, 168 },
    { "first-3696", 3696, 1, 129, 129 },
};

static void check(bool valid, const char* detail)
{
    if (!valid)
    {
        fprintf(stderr, "invalid screen: %s\n", detail);
        exit(2);
    }
}

static void format_path(char* path, int capacity, int written)
{
    check(written > 0 && written < capacity, "path overflow");
    check(path[0] != '\0', "empty path");
}

static void digest(const char* manifest, const char* key, char* dest)
{
    FILE* file = fopen(manifest, "r");
    check(file != NULL, manifest);
    int found = 0;
    char line[BUSTER_LINE];
    while (fgets(line, sizeof(line), file))
    {
        check(strlen(line) >= 68 && strspn(line, "0123456789abcdef") == 64 &&
              !strncmp(line + 64, "  ", 2) && line[strlen(line) - 1] == '\n', manifest);
        line[strlen(line) - 1] = '\0';
        if (!strcmp(line + 66, key))
        {
            memcpy(dest, line, 64);
            dest[64] = '\0';
            found += 1;
        }
    }
    check(!ferror(file) && !fclose(file), manifest);
    check(found == 1, key);
}

static int block_id(const char* arg)
{
    char* end = NULL;
    long id = strtol(arg, &end, 10);
    check(arg != end && !*end && id == 0, "bad block number");
    return (int)id;
}

static int groups(int id, Group* batch)
{
    int count = 0;
    if (id == 0)
    {
        memcpy(batch, focus, sizeof(focus));
        count = (int)(sizeof(focus) / sizeof(focus[0]));
    }
    else
    {
        int pad = ((id - 1) % BUSTER_PADS) * BUSTER_STEP;
        batch[0] = (Group){ "ctest220", pad, BUSTER_SOURCES, 1, BUSTER_SOURCES };
        batch[1] = (Group){ "tiny", pad, 1, 0, 0 };
        count = 2;
    }
    return count;
}

static int level_for(int block)
{
    return block == 0 || block > BUSTER_PADS ? 2 : 0;
}

static void image_name(char* key, int arm, int pad)
{
    int n = snprintf(key, BUSTER_PATH, "%s/p%d/buster-cc", names[arm], pad);
    format_path(key, BUSTER_PATH, n);
}

static void log_name(char* path, int id, const Group* group)
{
    int n = snprintf(path, BUSTER_PATH, "raw/%02d-%s.log", id, group->list);
    format_path(path, BUSTER_PATH, n);
}
