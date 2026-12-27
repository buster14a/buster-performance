// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Cross-check the attribution of non-sweep holds. No reads of logs, manifests or
// samples. Only type, opaque naming hash, receipt-file transitions and time leave.
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <inttypes.h>
#include <poll.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define BUSTER_LIMIT 2048

typedef struct
{
    char path[256];
    char id[17], kind;
    int wd, raw;
} Item;

static Item items[BUSTER_LIMIT];
static int count, monitor, parent;

static uint64_t stamp(clockid_t type)
{
    struct timespec t;
    if (clock_gettime(type, &t))
    {
        exit(2);
    }
    return (uint64_t)t.tv_sec * UINT64_C(1000000000) + (uint64_t)t.tv_nsec;
}

static void report(Item* p, const char* event)
{
    printf("%" PRIu64 " %c %s %s\n", stamp(CLOCK_MONOTONIC_RAW), p->kind, p->id, event);
}

static void raw(Item* p)
{
    char path[272];
    snprintf(path, sizeof(path), "%s/raw", p->path);
    p->raw = inotify_add_watch(monitor, path, IN_ONLYDIR | IN_DONT_FOLLOW | IN_CREATE | IN_MOVED_TO);
    if (p->raw > 0)
    {
        report(p, "watch");
    }
}

static void directory(const char* name)
{
    const size_t n = strlen(name);
    if (n > 23 && n < 256 && strspn(name + n - 16, "0123456789abcdef") == 16)
    {
        const char* id = name + n - 16;
        const char kind = !memcmp(id - 7, "-sweep-", 7) ? 'S' : !memcmp(id - 7, "-times-", 7) ? 'T' : !memcmp(id - 8, "-linker-", 8) ? 'L' : 0;
        struct stat st;
        if (kind && !lstat(name, &st) && S_ISDIR(st.st_mode))
        {
            if (count == BUSTER_LIMIT)
            {
                exit(2);
            }
            Item* p = &items[count];
            p->kind = kind;
            strcpy(p->id, id);
            strcpy(p->path, name);
            p->wd = inotify_add_watch(monitor, name, IN_ONLYDIR | IN_DONT_FOLLOW | IN_CREATE | IN_MOVED_TO | IN_CLOSE_WRITE);
            if (p->wd > 0)
            {
                count++;
                raw(p);
            }
        }
    }
}

static void event(const struct inotify_event* e)
{
    if (e->mask & IN_Q_OVERFLOW)
    {
        exit(2);
    }
    if (e->wd == parent && (e->mask & IN_ISDIR) && e->len)
    {
        directory(e->name);
    }
    else if (e->len)
    {
        for (int i = 0; i < count; i++)
        {
            Item* p = &items[i];
            if (e->wd == p->wd && !strcmp(e->name, "raw") && (e->mask & IN_ISDIR))
            {
                raw(p);
            }
            if (e->wd == p->wd && !strcmp(e->name, "run.log"))
            {
                report(p, e->mask & IN_CLOSE_WRITE ? "close" : "create");
            }
            if (e->wd == p->raw)
            {
                const char* end = strrchr(e->name, '.');
                if (end && !strcmp(end, ".part") && (e->mask & IN_CREATE))
                {
                    report(p, "part");
                }
                if (end && !strcmp(end, ".raw") && (e->mask & IN_MOVED_TO))
                {
                    report(p, "rename");
                }
            }
        }
    }
}

int main(int argc, char** argv)
{
    const long seconds = argc == 2 ? strtol(argv[1], NULL, 10) : 0;
    monitor = inotify_init1(IN_CLOEXEC);
    parent = inotify_add_watch(monitor, ".", IN_CREATE | IN_MOVED_TO | IN_ONLYDIR);
    DIR* dir = opendir(".");
    if (seconds <= 0 || seconds > 79200 || !dir || parent <= 0)
    {
        exit(2);
    }
    const uint64_t stop = stamp(CLOCK_MONOTONIC_RAW) + (uint64_t)seconds * UINT64_C(1000000000);
    for (struct dirent* d; (d = readdir(dir));)
    {
        directory(d->d_name);
    }
    closedir(dir);
    uint64_t beat = 0;
    while (stamp(CLOCK_MONOTONIC_RAW) < stop)
    {
        if (stamp(CLOCK_MONOTONIC_RAW) >= beat)
        {
            printf("%" PRIu64 " cpu %" PRIu64 "\n", stamp(CLOCK_MONOTONIC_RAW), stamp(CLOCK_PROCESS_CPUTIME_ID));
            beat = stamp(CLOCK_MONOTONIC_RAW) + UINT64_C(60000000000);
        }
        if (fflush(stdout))
        {
            exit(2);
        }
        struct pollfd fd = { .fd = monitor, .events = POLLIN };
        const int rc = poll(&fd, 1, 15000);
        if (rc < 0 && errno != EINTR)
        {
            exit(2);
        }
        if (rc > 0)
        {
            union { struct inotify_event e; char buf[16384]; } data;
            const ssize_t n = read(monitor, data.buf, sizeof(data.buf));
            if (n <= 0)
            {
                exit(2);
            }
            for (size_t pos = 0; pos < (size_t)n;)
            {
                struct inotify_event* e = (struct inotify_event*)(data.buf + pos);
                event(e);
                pos += sizeof(*e) + e->len;
            }
        }
    }
    printf("%" PRIu64 " cpu %" PRIu64 "\n", stamp(CLOCK_MONOTONIC_RAW), stamp(CLOCK_PROCESS_CPUTIME_ID));
    close(monitor);
    return 0;
}
