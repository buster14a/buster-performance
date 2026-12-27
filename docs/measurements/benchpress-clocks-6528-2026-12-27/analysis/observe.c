// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// One 9700X clock census for buster#6528. Read metadata only. Never take, test or alter a lock.
// Monotonic-raw ns. A snapshot is bracketed by its two times, events are stamped on wake-up.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <time.h>
#include <unistd.h>

#define BUSTER_NS UINT64_C(1000000000)
#define BUSTER_ROOT "/var/lib/buster-9700x"
#define BUSTER_SETTLE "/usr/local/libexec/buster-9700x/settle"
#define BUSTER_MAX 65536
#define BUSTER_CLAIM 128

static const char* const files[] = {
    BUSTER_ROOT "/lock",
    ".wf-sweep-cc-full",
    ".wf-sweep-cc-subset",
    ".wf-sweep-opt-full",
    ".wf-sweep-opt-subset",
    ".wf-sweep-cxx-subset",
};
static struct stat nodes[6];
static int wd[6];
static int owner;
static int settle;
static int ci;
static int monitor;
static char root[4096];
static uint64_t start;
static int changes;
static unsigned scans;
static dev_t device;

typedef struct Actor Actor;
struct Actor
{
    int pid;
    char manifest[17];
    int watch_raw;
    int watch_manifest;
    int number;
    unsigned seen;
};

static Actor actors[BUSTER_MAX];
static int actor_count;
static int next_number;
static char previous[4096];
static uint64_t last_from;
static uint64_t last_to;
static uint64_t printed;

static uint64_t now(clockid_t clock)
{
    struct timespec ts;
    if (clock_gettime(clock, &ts) != 0)
    {
        exit(2);
    }
    return (uint64_t)ts.tv_sec * BUSTER_NS + (uint64_t)ts.tv_nsec;
}

static uint64_t tick(void)
{
    return now(CLOCK_MONOTONIC_RAW) - start;
}

static void die(const char* why)
{
    fprintf(stderr, "%s (%d)\n", why, errno);
    exit(2);
}

static void watches(void)
{
    for (unsigned i = 0; i < 6; i++)
    {
        if (wd[i] <= 0 && stat(files[i], &nodes[i]) == 0)
        {
            wd[i] = inotify_add_watch(monitor, files[i], IN_OPEN | IN_CLOSE);
            if (wd[i] <= 0)
            {
                die("watch lock");
            }
        }
    }
}

// Directory names are private. Only the opaque on-disk manifest ID of a standard sweep is emitted.
// Never read owner, cmdline, environment, controller output, receipts or source files.
static void identify(Actor* a)
{
    char path[4096];
    char link[64];
    snprintf(link, sizeof(link), "/proc/%d/cwd", a->pid);
    const ssize_t len = readlink(link, path, sizeof(path) - 1);
    const size_t n = strlen(root);
    if (len > (ssize_t)(n + 24) && memcmp(path, root, n) == 0 && path[n] == '/')
    {
        path[len] = '\0';
        const char* suffix = path + len - 16;
        if (strchr(path + n + 1, '/') == NULL && memcmp(suffix - 7, "-sweep-", 7) == 0 && strspn(suffix, "0123456789abcdef") == 16)
        {
            memcpy(a->manifest, suffix, 17);
            for (int i = 0; i < actor_count; i++)
            {
                if (&actors[i] != a && actors[i].watch_raw > 0 && strcmp(a->manifest, actors[i].manifest) == 0)
                {
                    a->watch_raw = actors[i].watch_raw;
                    a->watch_manifest = actors[i].watch_manifest;
                }
            }
            if (a->watch_raw == 0)
            {
                char name[4112];
                snprintf(name, sizeof(name), "%s/raw", path);
                a->watch_raw = inotify_add_watch(monitor, name, IN_ONLYDIR | IN_DONT_FOLLOW | IN_CREATE | IN_MOVED_TO);
                snprintf(name, sizeof(name), "%s/manifest", path);
                a->watch_manifest = inotify_add_watch(monitor, name, IN_DONT_FOLLOW | IN_OPEN);
            }
        }
    }
}

// An acquisition belongs to the kernel FLOCK identifier (flock child's PID even after it exits).
// Replace it by a sequential number before printing. A reappearing PID after absence gets a new ID.
static int actor(int pid)
{
    Actor* a = NULL;
    for (int i = actor_count - 1; i >= 0 && a == NULL; i--)
    {
        if (actors[i].pid == pid && actors[i].seen + 1 >= scans)
        {
            a = &actors[i];
        }
    }
    if (!a)
    {
        if (actor_count == BUSTER_MAX)
        {
            die("too many requests");
        }
        a = &actors[actor_count++];
        a->pid = pid;
        a->number = ++next_number;
        identify(a);
        if (a->manifest[0])
        {
            printf("%" PRIu64 " id %d %s %d\n", tick(), a->number, a->manifest, a->watch_raw > 0 && a->watch_manifest > 0);
        }
    }
    a->seen = scans;
    return a->number;
}

static void save(uint64_t lo, uint64_t hi, const char* state)
{
    printf("%" PRIu64 " locks %" PRIu64 "%s\n", lo, hi, state);
    printed = hi;
}

// Keep BOTH sides of every observed transition, so replay can bound blocked time.
static void sample(void)
{
    char state[4096] = "";
    size_t used = 0;
    char line[1024];
    const uint64_t before = tick();
    FILE* f = fopen("/proc/locks", "r");
    if (f == NULL)
    {
        die("open lock table");
    }
    scans++;
    while (fgets(line, sizeof(line), f))
    {
        char* p = strchr(line, ' ');
        if (!p || !strstr(p, "FLOCK"))
        {
            continue;
        }
        int pid;
        unsigned maj;
        unsigned min;
        unsigned long long ino;
        p += strspn(p, " ");
        const bool waiting = strncmp(p, "-> ", 3) == 0;
        if (sscanf(p + (waiting ? 3 : 0), "FLOCK ADVISORY WRITE %d %x:%x:%llu", &pid, &maj, &min, &ino) == 4)
        {
            for (int i = 0; i < 6; i++)
            {
                if (wd[i] > 0 && nodes[i].st_ino == ino && device == makedev(maj, min))
                {
                    const int length = snprintf(state + used, sizeof(state) - used, " %c%c%d", "MABCDE"[i], waiting ? '-' : '+', actor(pid));
                    if (length <= 0 || (size_t)length >= sizeof(state) - used)
                    {
                        die("snapshot size");
                    }
                    used += (size_t)length;
                }
            }
        }
    }
    if (ferror(f) || fclose(f))
    {
        die("read lock table");
    }
    const uint64_t after = tick();
    if (scans == 1 || strcmp(state, previous) != 0 || after - printed >= 60 * BUSTER_NS)
    {
        if (printed != last_to)
        {
            save(last_from, last_to, previous);
        }
        save(before, after, state);
        strcpy(previous, state);
        changes++;
    }
    last_from = before;
    last_to = after;
}

static bool cell_name(const char* name)
{
    static const char* const pads[] = { "0", "528", "1056", "1584", "2112", "2640", "3168", "3696" };
    static const char* const corpora[] = { "sqlite3", "shell", "raddbg", "radbin", "lnk", "lua33", "ctest220", "musl1336", "headers" };
    bool allowed = false;
    for (int p = 0; p < 8 && !allowed; p++)
    {
        for (int c = 0; c < 9 && !allowed; c++)
        {
            char prefix[64];
            const int len = snprintf(prefix, sizeof(prefix), "p%s-%s", pads[p], corpora[c]);
            if (strncmp(name, prefix, (size_t)len) == 0)
            {
                const char* end = name + len;
                end += strncmp(end, "-again", 6) == 0 ? 6 : 0;
                allowed = !strcmp(end, ".part") || !strcmp(end, ".raw");
            }
        }
    }
    return allowed;
}

static bool event(const struct inotify_event* e, uint64_t t)
{
    bool transition = false;
    if (e->mask & IN_Q_OVERFLOW)
    {
        die("inotify queue overflow");
    }
    if (e->wd == owner)
    {
        struct stat st;
        const char* kind = stat(BUSTER_ROOT "/owner", &st) ? "unknown" : st.st_size ? "set" : "clear";
        printf("%" PRIu64 " %s\n", t, kind);
        transition = true;
    }
    else if (e->wd == settle)
    {
        printf("%" PRIu64 " settle%c\n", t, (e->mask & IN_OPEN) ? '+' : '-');
        transition = true;
    }
    else if (e->wd == ci)
    {
        if (!strcmp(e->name, "ci.pid") || !strcmp(e->name, "ci-waiting") || !strcmp(e->name, "ci-done"))
        {
            printf("%" PRIu64 " %s%c\n", t, e->name, (e->mask & IN_CREATE) ? '+' : '-');
            transition = true;
        }
    }
    else
    {
        for (int i = 0; i < 6; i++)
        {
            if (e->wd == wd[i])
            {
                printf("%" PRIu64 " %s %c\n", t, (e->mask & IN_OPEN) ? "open" : "close", "MABCDE"[i]);
                transition = true;
            }
        }
        for (int i = 0; i < actor_count && !transition; i++)
        {
            Actor* a = &actors[i];
            if (a->watch_manifest == e->wd || a->watch_raw == e->wd)
            {
                if (e->mask & IN_IGNORED)
                {
                    a->watch_raw = -1;
                    a->watch_manifest = -1;
                }
                else if (a->watch_manifest == e->wd)
                {
                    printf("%" PRIu64 " manifest %s\n", t, a->manifest);
                    break;
                }
                else if (e->len && cell_name(e->name))
                {
                    printf("%" PRIu64 " %s %s %s\n", t, e->mask & IN_CREATE ? "part" : "rename", a->manifest, e->name);
                    break;
                }
            }
        }
    }
    return transition;
}

static void sync_time(void)
{
    const uint64_t before = tick();
    const uint64_t epoch = now(CLOCK_REALTIME);
    const uint64_t after = tick();
    printf("%" PRIu64 " time %" PRIu64 " %" PRIu64 " %u %d %" PRIu64 "\n", before, epoch, after, scans, changes, now(CLOCK_PROCESS_CPUTIME_ID));
}

int main(int argc, char** argv)
{
    const bool edges = argc == 4 && !strcmp(argv[3], "edges");
    const long seconds = (argc == 3 || edges) ? strtol(argv[1], NULL, 10) : 0;
    if (seconds < 1 || seconds > 82800 || !getcwd(root, sizeof(root)))
    {
        die("run from bench root with seconds");
    }
    // proc reports the btrfs superblock, whereas stat reports one device per subvolume.
    unsigned maj;
    unsigned min;
    if (sscanf(argv[2], "%u:%u", &maj, &min) != 2)
    {
        die("mount major:minor");
    }
    device = makedev(maj, min);
    monitor = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
    owner = inotify_add_watch(monitor, BUSTER_ROOT "/owner", IN_CLOSE_WRITE);
    settle = inotify_add_watch(monitor, BUSTER_SETTLE, IN_OPEN | IN_CLOSE_NOWRITE);
    ci = inotify_add_watch(monitor, BUSTER_ROOT, IN_CREATE | IN_DELETE);
    watches();
    if (owner <= 0 || settle <= 0 || ci <= 0 || wd[0] <= 0)
    {
        die("install clocks");
    }
    start = now(CLOCK_MONOTONIC_RAW);
    printf("0 origin %" PRIu64 "\n", start);
    uint64_t beat = 0;
    uint64_t resample = 0;
    uint64_t regular = 0;
    while (tick() < (uint64_t)seconds * BUSTER_NS)
    {
        const uint64_t before = tick();
        if (before >= beat)
        {
            sync_time();
            watches();
            beat = before + 60 * BUSTER_NS;
        }
        if (before >= regular || (resample && before >= resample))
        {
            if (!edges)
            {
                sample();
            }
            if (before >= resample)
            {
                resample = 0;
            }
            regular = before + (edges ? 15 : 2) * BUSTER_NS;
        }
        fflush(stdout);
        if (ferror(stdout))
        {
            die("write");
        }
        const uint64_t deadline = resample && resample < regular ? resample : regular;
        const uint64_t here = tick();
        struct pollfd fd = { .fd = monitor, .events = POLLIN };
        const int timeout = here < deadline ? (int)((deadline - here + 999999) / 1000000) : 0;
        const int rc = poll(&fd, 1, timeout);
        if (rc < 0 && errno != EINTR)
        {
            die("poll");
        }
        if (rc > 0)
        {
            union { struct inotify_event e; char buf[16384]; } data;
            const ssize_t n = read(monitor, data.buf, sizeof(data.buf));
            const uint64_t wake = tick();
            bool transition = false;
            if (n <= 0)
            {
                die("watch");
            }
            for (size_t pos = 0; pos < (size_t)n;)
            {
                struct inotify_event* e = (struct inotify_event*)(data.buf + pos);
                transition |= event(e, wake);
                pos += sizeof(*e) + e->len;
            }
            if (transition && !edges)
            {
                sample();
                resample = wake + 12000000;
            }
        }
    }
    if (!edges)
    {
        sample();
    }
    if (last_to != printed)
    {
        save(last_from, last_to, previous);
    }
    sync_time();
    close(monitor);
    return 0;
}
