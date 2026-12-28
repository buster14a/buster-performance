// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md in Buster.
// Input is a serial, two-driver cold2 verify trace from strace -f -qq -s 0.
// Emit counts only. No path, environment, source, argument list or PID leaves this reader.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Lookup Lookup;
struct Lookup
{
    unsigned files;
    unsigned missing;
    unsigned failed;
    unsigned directories;
    unsigned absent;
    unsigned relative;
    unsigned misses;
    unsigned slash_miss;
    unsigned status;
    unsigned access;
    unsigned dents;
    unsigned entries;
    unsigned reads;
    unsigned long bytes;
};

static const char* const projects[] = { "sqlite3", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk" };
static const unsigned units[] = { 1, 33, 1336, 220, 1, 1, 1 };

static void require(bool test)
{
    if (!test)
    {
        fputs("Unexpected driver or trace format\n", stderr);
        exit(1);
    }
}

static void row(unsigned child, const Lookup* r)
{
    unsigned g = 0;
    unsigned local = child / 2;
    while (g < sizeof(units) / sizeof(units[0]) && local >= units[g])
    {
        local -= units[g];
        g += 1;
    }
    require(g < sizeof(units) / sizeof(units[0]) && r->files != 0 && r->reads != 0);
    printf("%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%lu\n",
           projects[g], local, child % 2, r->files, r->missing, r->failed,
           r->directories, r->absent, r->relative, r->misses, r->slash_miss,
           r->status, r->access, r->dents, r->entries, r->reads, r->bytes);
}

static void observe(Lookup* r, const char* line)
{
    const char* const sep = strrchr(line, '=');
    require(sep != NULL && strstr(line, "<unfinished") == NULL);
    const long result = strtol(sep + 1, NULL, 10);
    if ((strncmp(line, "openat(", 7) == 0 || strncmp(line, "open(", 5) == 0) && strstr(line, "O_RDONLY") != NULL)
    {
        if (strstr(line, "O_DIRECTORY") != NULL)
        {
            r->directories += 1;
            r->absent += result < 0;
        }
        else
        {
            const bool missing = strstr(sep, " ENOENT ") != NULL;
            r->files += 1;
            r->missing += missing;
            r->failed += result < 0 && !missing;
            if (strncmp(line, "openat(", 7) == 0 && strncmp(line + 7, "AT_FDCWD", 8) != 0)
            {
                r->relative += 1;
                r->misses += missing;
                r->slash_miss += missing && strchr(line, '/') != NULL;
            }
        }
    }
    else if (strncmp(line, "getdents64(", 11) == 0)
    {
        r->dents += 1;
        if (result > 0)
        {
            const char* const comment = strstr(line, "/* ");
            require(comment != NULL);
            r->entries += (unsigned)strtoul(comment + 3, NULL, 10);
        }
    }
    else if (strncmp(line, "read(", 5) == 0)
    {
        r->reads += 1;
        if (result > 0)
        {
            r->bytes += (unsigned long)result;
        }
    }
    else if (strstr(line, "access") != NULL)
    {
        r->access += 1;
    }
    else if (strstr(line, "stat") != NULL)
    {
        r->status += 1;
    }
}

int main(void)
{
    char line[32768];
    unsigned children = 0;
    long parent = -1;
    long active = -1;
    Lookup r = { 0 };
    puts("project\tunit\tside\topen_ro\tenoent\tother_failure\topen_dir\tdir_failure\tanchored\tanchor_miss\tslash_miss\tstatus\taccess\tdents\tentries\tread\tread_B");
    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        require(strchr(line, '\n') != NULL);
        char* rest = NULL;
        const long pid = strtol(line, &rest, 10);
        require(pid > 0 && rest != NULL);
        rest += strspn(rest, " \t");
        if (parent < 0)
        {
            parent = pid;
        }
        if (pid != parent && strncmp(rest, "execve(", 7) == 0)
        {
            if (children != 0)
            {
                row(children - 1, &r);
            }
            children += 1;
            active = pid;
            r = (Lookup){ 0 };
        }
        else if (pid == active)
        {
            observe(&r, rest);
        }
    }
    require(children == 3186 && !ferror(stdin));
    row(children - 1, &r);
    return 0;
}
