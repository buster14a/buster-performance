// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Adapted from startup-00129 at 101f94fc64. Reconstruct the frozen input
// order once for both the hardware capture and the offline reader.
#pragma once

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    BUSTER_ARMS = 6,
    BUSTER_GROUPS = 16,
    BUSTER_CANDIDATE = 5,
    BUSTER_COPIES = 4,
    BUSTER_REPEATS = 28,
    BUSTER_SOURCES = 220,
    BUSTER_PADS = 8,
    BUSTER_STEP = 528,
    BUSTER_HEX = 65,
    BUSTER_PATH = 256,
    BUSTER_LINE = 1024,
};

static const char* const names[BUSTER_ARMS] = {
    "t4p",
    "t4s",
    "t5p",
    "t5s",
    "t6p",
    "t6s",
};

static const char* const manifests[BUSTER_ARMS] = {
    "build/frozen.sha256",
    "build/frozen.sha256",
    "build/trial.sha256",
    "build/trial.sha256",
    "build/private.sha256",
    "build/layout.sha256",
};

typedef struct Group Group;
struct Group
{
    char list[24];
    int level;
    int pad;
    int count;
    int inputs[BUSTER_SOURCES];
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
    check(arg != end && !*end && id >= 0 && id <= BUSTER_GROUPS, "bad block number");
    return (int)id;
}

static void focus_panel(Group* batch)
{
    FILE* file = fopen("focus.tsv", "r");
    check(file != NULL, "focus.tsv");
    char line[BUSTER_LINE];
    check(fgets(line, sizeof(line), file) && !strcmp(line, "level\tpad\tinput\tprior_direct\tconditionals\n"), "focus header");
    int rows = 0;
    int prior = 0;
    int conditional = 0;
    int previous = 0;
    while (fgets(line, sizeof(line), file))
    {
        int level;
        int pad;
        int id;
        int direct;
        int count;
        int end = 0;
        int n = sscanf(line, "%1d\t%4d\t%5d.c\t%1d\t%2d%n", &level, &pad, &id, &direct, &count, &end);
        check(n == 5 && !strcmp(line + end, "\n"), "focus row");
        check((level == 0 || level == 2) && pad >= 0 && pad % BUSTER_STEP == 0 && pad / BUSTER_STEP < BUSTER_PADS, "focus placement");
        check(id > 0 && id <= BUSTER_SOURCES && (direct == 0 || (direct == 1 && level == 0)) &&
              count >= 0 && (direct || count), "focus selection");
        int index = (level / 2) * BUSTER_PADS + pad / BUSTER_STEP;
        int serial = index * BUSTER_SOURCES + id;
        check(serial > previous, "duplicate or out of order focus row");
        previous = serial;
        Group* group = &batch[index];
        group->inputs[group->count] = id;
        group->count += 1;
        prior += direct;
        conditional += count > 0;
        rows += 1;
    }
    check(!ferror(file) && !fclose(file), "read focus");
    check(rows == 350 && prior == 72 && conditional == 288, "focus coverage");
    for (int i = 0; i < BUSTER_GROUPS; i += 1)
    {
        Group* group = &batch[i];
        group->level = 2 * (i / BUSTER_PADS);
        group->pad = (i % BUSTER_PADS) * BUSTER_STEP;
        check(group->count >= 18, "focus size");
        int n = snprintf(group->list, sizeof(group->list), "f%d-%d", group->level, group->pad);
        format_path(group->list, sizeof(group->list), n);
    }
}

static int groups(int block, Group* batch)
{
    int count = 2;
    if (block == 0)
    {
        focus_panel(batch);
        count = BUSTER_GROUPS;
    }
    else
    {
        for (int i = 0; i < count; i += 1)
        {
            batch[i].level = block <= BUSTER_PADS ? 0 : 2;
            batch[i].pad = ((block - 1) % BUSTER_PADS) * BUSTER_STEP;
        }
        memcpy(batch[0].list, "ctest220", sizeof("ctest220"));
        batch[0].count = BUSTER_SOURCES;
        for (int i = 0; i < BUSTER_SOURCES; i += 1)
        {
            batch[0].inputs[i] = i + 1;
        }
        memcpy(batch[1].list, "tiny", sizeof("tiny"));
        batch[1].count = 1;
        batch[1].inputs[0] = 0;
    }
    return count;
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
