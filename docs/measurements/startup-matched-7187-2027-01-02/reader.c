// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Offline reader for the singleton streams. Resolve mappings before consulting
// archived site identities. Keep the actual ordered events in the output.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long Address;

typedef struct
{
    Address base;
    Address size;
    Address offset;
} Range;

typedef struct
{
    char arm[8];
    int pad;
    char name[64];
    Range map;
} Section;

typedef struct
{
    int index;
    int pad;
    int round;
    int copy;
    char arm[8];
    char name[16];
    char path[128];
    unsigned long inode;
    int wait;
    int samples;
} Launch;

typedef struct
{
    unsigned parent;
    unsigned child;
    bool exec;
    bool exited;
    Range libc;
    Range spawn;
    Range stack;
    Range text;
    Range ro;
    Range data;
    Range anon;
    int perf;
    int spawn_hits;
    int entry;
    int fetch;
    int readonly;
    int bss;
    int stack_hits;
    int kernel_stack;
    int other;
    int fixed;
    int unique;
    Address page[256];
} Trace;

static Section sections[256];
static size_t section_count;
static FILE* events;
static FILE* children;
static int current;
static double last_child_time;

static void require(bool ok, const char* detail)
{
    if (!ok)
    {
        fprintf(stderr, "trace %d: %s\n", current, detail);
        exit(2);
    }
}

static FILE* open_file(const char* path, const char* mode)
{
    FILE* file = fopen(path, mode);
    require(file != NULL, path);
    return file;
}

static void finish(FILE* file)
{
    require(!ferror(file) && !fclose(file), "I/O");
}

static bool contains(Range map, Address value)
{
    return value >= map.base && value - map.base < map.size;
}

static void load_sections(const char* path)
{
    FILE* file = open_file(path, "r");
    char line[512];
    require(fgets(line, sizeof(line), file) != NULL, "section header");
    while (fgets(line, sizeof(line), file))
    {
        require(section_count < sizeof(sections) / sizeof(*sections), "section capacity");
        Section* s = &sections[section_count++];
        require(sscanf(line, "%7s %d %63s %lx %lx %lx", s->arm, &s->pad, s->name,
                       &s->map.base, &s->map.offset, &s->map.size) == 6, "section");
    }
    finish(file);
}

static const Section* section(const Launch* a, Address value)
{
    const Section* found = NULL;
    for (size_t i = 0; i < section_count; i++)
    {
        const Section* s = &sections[i];
        if (s->pad == a->pad && !strcmp(s->arm, a->arm) && contains(s->map, value))
        {
            found = s;
            break;
        }
    }
    return found;
}

static void mapping(const Launch* a, Trace* t, const char* record, const char* comm, unsigned pid)
{
    unsigned owner, tid;
    Range m;
    const char* perms = strstr(record, "]: ");
    require(perms != NULL, "map permissions");
    require(sscanf(record, "PERF_RECORD_MMAP2 %u/%u: [%lx(%lx) @ %lx",
                   &owner, &tid, &m.base, &m.size, &m.offset) == 5, "map format");
    require(owner == pid && owner == tid && m.size != 0, "map owner");
    perms += 3;
    if (!strcmp(comm, "fault-child") && t->parent == pid && !t->child)
    {
        if (!strcmp(perms, "r-xp /usr/lib/libc.so.6\n"))
        {
            t->libc = m;
        }
        if (!strcmp(perms, "rw-p //anon\n") && m.size == 0x9000)
        {
            t->spawn = m;
        }
    }
    if (t->child && t->child == pid && t->exec)
    {
        require(!strcmp(comm, a->name), "map image");
        if (!strcmp(perms, "rw-p [stack]\n"))
        {
            require(!t->stack.size, "stack duplicated");
            t->stack = m;
        }
        else if (!strcmp(perms, "rw-p //anon\n") && m.size > 4096)
        {
            t->anon = m;
        }
        else if (strstr(perms, "/dev/shm/"))
        {
            char hex[32], path[128];
            unsigned long ino;
            require(sscanf(record, "PERF_RECORD_MMAP2 %*s %*s @ %*s %31s %lu", hex, &ino) == 2 &&
                    sscanf(perms, "%*s %127s", path) == 1 && ino == a->inode && !strcmp(path, a->path),
                    "image mapping inode/path");
            Range* dst = !strncmp(perms, "r-xp ", 5) ? &t->text :
                         !strncmp(perms, "r--p ", 5) ? &t->ro : &t->data;
            require(dst->size == 0, "duplicate file mapping");
            *dst = m;
        }
    }
}

static void sample(const Launch* a, Trace* t, Address addr, Address ip, bool kernel, const char* symbol)
{
    const char* kind = "unknown";
    const char* sec = "-";
    unsigned seq = 0;
    bool fixed = false;
    if (!t->exec)
    {
        if (!kernel && contains(t->libc, ip))
        {
            Address offset = ip - t->libc.base + t->libc.offset;
            if (offset == 0x12072a && contains(t->spawn, addr) && addr == t->spawn.base + t->spawn.size - 8)
            {
                kind = "spawn";
                t->spawn_hits++;
            }
            else if (offset == 0xe6e00 && ip == addr)
            {
                kind = "execve";
                t->entry++;
            }
        }
    }
    else if (contains(t->stack, addr))
    {
        require(kernel || contains(t->text, ip), "stack instruction");
        kind = "stack";
        t->stack_hits++;
        t->kernel_stack += kernel;
    }
    else
    {
        const Section* s = section(a, addr);
        if (s)
        {
            sec = s->name;
        }
        // The final byte of the four-byte vpxor crosses into the next page.
        // See build/crossing.txt and archived site 44 for both 3168 images.
        bool crossing = a->pad == 3168 && ip == 0x55fffd && addr == 0x560000 &&
                        !strcmp(symbol, "wf_intern_sort_rest+0x1ad");
        if (contains(t->text, addr) && (addr == ip || crossing) && !strcmp(sec, ".text"))
        {
            kind = "fetch";
            t->fetch++;
            fixed = true;
        }
        else if (contains(t->ro, addr) && (addr == 0x400040 || !strcmp(sec, ".cc_ro")))
        {
            if (addr == 0x400040)
            {
                sec = "ELF";
            }
            kind = "readonly";
            t->readonly++;
            fixed = true;
        }
        else if (!strcmp(sec, ".bss") && (contains(t->anon, addr) || contains(t->data, addr)))
        {
            kind = "bss";
            t->bss++;
            fixed = true;
        }
        if (fixed)
        {
            require(kernel || contains(t->text, ip), "compiler instruction");
            if (s && strcmp(sec, ".bss"))
            {
                Range filemap = contains(t->text, addr) ? t->text : t->ro;
                require(addr - filemap.base + filemap.offset == addr - s->map.base + s->map.offset,
                        "ELF file offset");
            }
            Address page = addr & ~4095UL;
            bool seen = false;
            for (int i = 0; i < t->unique; i++)
            {
                seen |= t->page[i] == page;
            }
            if (!seen)
            {
                require(t->unique < 256, "page capacity");
                t->page[t->unique++] = page;
            }
            seq = ++t->fixed;
        }
    }
    t->other += !strcmp(kind, "unknown");
    t->perf++;
    fprintf(events, "%d\t%d\t%s\t%d\t%d\t%s\t%s\t%u\t%lx\t%lx\t%lx\t%lx\t%s\t%s\n",
            a->index, a->pad, a->arm, a->round, t->perf, t->exec ? "post" : "pre", kind, seq, addr,
            addr & ~4095UL, addr & ~65535UL, ip, sec, symbol);
}

static void read_stream(const Launch* a)
{
    char path[64];
    snprintf(path, sizeof(path), "raw/%03d.script", a->index);
    FILE* file = open_file(path, "r");
    Trace t = { 0 };
    int total = 0;
    char line[4096];
    while (fgets(line, sizeof(line), file))
    {
        require(strchr(line, '\n') && !strstr(line, "PERF_RECORD_LOST"), "truncated or lost event");
        char comm[64], mode[16];
        unsigned pid, tid;
        require(sscanf(line, "%63s %u/%u %15s", comm, &pid, &tid, mode) == 4 && pid == tid, "pid");
        const char* rec = strstr(line, "PERF_RECORD_");
        if (rec && strstr(rec, "PERF_RECORD_FORK("))
        {
            unsigned child, thread, parent, leader;
            require(sscanf(rec, "PERF_RECORD_FORK(%u:%u):(%u:%u)", &child, &thread, &parent, &leader) == 4 &&
                    !t.child && child == thread && child && child != pid && parent == pid &&
                    leader == pid && t.parent == pid && !strcmp(comm, "fault-child"), "fork");
            t.child = child;
        }
        else if (rec && strstr(rec, "PERF_RECORD_COMM exec:"))
        {
            char exe[64];
            unsigned id, task;
            require(sscanf(rec, "PERF_RECORD_COMM exec: %63[^:]:%u/%u", exe, &id, &task) == 3 &&
                    id == pid && task == pid && !strcmp(exe, comm), "exec record");
            if (!strcmp(comm, "fault-child"))
            {
                require(!t.parent && !t.child, "second launcher");
                t.parent = pid;
            }
            else if (t.child && pid == t.child)
            {
                require(!t.exec && !t.exited && !strcmp(comm, a->name), "exec identity");
                t.exec = true;
            }
        }
        else if (rec && strstr(rec, "PERF_RECORD_EXIT(") && t.child && pid == t.child)
        {
            unsigned child, thread, parent, leader;
            require(sscanf(rec, "PERF_RECORD_EXIT(%u:%u):(%u:%u)", &child, &thread, &parent, &leader) == 4 &&
                    child == pid && thread == pid && parent == t.parent && leader == t.parent &&
                    t.exec && !t.exited, "child exit");
            t.exited = true;
        }
        else if (rec && strstr(rec, "PERF_RECORD_MMAP2 "))
        {
            mapping(a, &t, rec, comm, pid);
        }
        else if (!rec)
        {
            Address addr, ip;
            unsigned period;
            double time;
            char symbol[256];
            require(sscanf(line, "%*s %*s %*s %lf: %u %lx %*s %*s %lx %255s",
                           &time, &period, &addr, &ip, symbol) == 5 && period == 1, "sample fields");
            bool kernel = mode[0] == 'K';
            require((kernel && ip == 0) || (mode[0] == 'U' && ip && ip < (1UL << 63)), "IP redaction");
            total++;
            if (t.child && pid == t.child)
            {
                require(!t.exited && !strcmp(comm, t.exec ? a->name : "fault-child"), "task phase");
                require(time >= last_child_time, "child time order");
                last_child_time = time;
                sample(a, &t, addr, ip, kernel, symbol);
            }
        }
    }
    finish(file);
    require(total == a->samples, "perf sample count");
    require(t.parent && t.child && t.exec && t.exited, "incomplete task");
    require(t.libc.size && t.spawn.size && t.stack.size && t.text.size && t.ro.size &&
            t.data.size && t.anon.size, "incomplete mappings");
    int gap = a->wait - t.perf;
    require(gap >= 0, "negative wait4 gap");
    require(a->wait == gap + t.spawn_hits + t.entry + t.fixed + t.stack_hits + t.other, "accounting");
    fprintf(children, "%d\t%d\t%d\t%s\t%d\t%lu\t%u\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
            a->index, a->round, a->pad, a->arm, a->copy, a->inode, t.parent, t.child,
            a->wait, t.perf, gap, t.spawn_hits, t.entry, t.fetch, t.readonly, t.bss,
            t.fixed, t.unique, t.stack_hits, t.kernel_stack, t.other);
}

int main(int argc, char** argv)
{
    require(argc == 2, "usage: reader sections.tsv < launches.tsv");
    load_sections(argv[1]);
    children = open_file("tables/children.tsv", "w");
    events = open_file("tables/events.tsv", "w");
    fputs("index\tround\tpad\tarm\tcopy\tinode\tlauncher_pid\tchild_pid\twait4\tperf\tgap\tspawn\texecve\t"
          "text\tro\tbss\tfixed\tdistinct_pages\tstack\tkernel_stack\tunknown\n", children);
    fputs("index\tpad\tarm\tround\tevent\tphase\tclass\tfixed_seq\taddress\tpage\twindow\tip\tsection\tip_symbol\n", events);
    char line[1024];
    require(fgets(line, sizeof(line), stdin) != NULL, "launch header");
    while (fgets(line, sizeof(line), stdin))
    {
        Launch a = { 0 };
        require(sscanf(line, "%d %*d %d %d %*d %7s %d %15s %*d %127s %lu %d %*d %d",
                       &a.index, &a.round, &a.pad, a.arm, &a.copy, a.name, a.path,
                       &a.inode, &a.wait, &a.samples) == 10 && a.index == current, "launch");
        read_stream(&a);
        current++;
    }
    require(!ferror(stdin) && current == 112, "launch count");
    finish(events);
    finish(children);
    return 0;
}
