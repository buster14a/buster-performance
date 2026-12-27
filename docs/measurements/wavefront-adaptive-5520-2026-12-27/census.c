// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compress --opt-list from compile build (stock main,o1,none then p0..p5).
// Every driver's index resets at each nonempty TU. o0 has no --opt-list.
// Join on TU and index and require matching names and capture features.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MaxFunctions = 50000,
#ifdef BUSTER_FOLLOW
    Policies = 1,
    Stock = 1,
#else
    Policies = 6,
    Stock = 3,
#endif
    Drivers = Stock + Policies,
};
typedef struct Entry Entry;
struct Entry
{
    char name[192];
    unsigned tokens;
    unsigned repeat;
    unsigned unit;
    unsigned index;
    char outcome[Policies + 1];
    unsigned eligible;
};
static Entry entries[MaxFunctions];

static void check(int ok, const char* line)
{
    if (!ok)
    {
        fprintf(stderr, "Bad function list near %s\n", line);
        exit(1);
    }
}

int main(void)
{
    char line[1024];
    unsigned count = 0;
    while (fgets(line, sizeof(line), stdin))
    {
        count += !strncmp(line, "decision ", 9);
    }
    check(!ferror(stdin) && count && count % Policies == 0 && fseek(stdin, 0, SEEK_SET) == 0, "decision count");
    count /= Policies;
    unsigned position = 0;
    unsigned unit = 0;
    unsigned driver = 0;
    unsigned expected = 0;
    unsigned id = 0;
    unsigned tokens = 0;
    unsigned repeat = 0;
    unsigned eligible = 0;
    int pending = 0;
    while (fgets(line, sizeof(line), stdin))
    {
        check(strchr(line, '\n') != NULL, line);
        if (!strncmp(line, "decision ", 9))
        {
            check(!pending && sscanf(line, "decision %u %u %u %u", &id, &tokens, &repeat, &eligible) == 4, line);
            pending = 1;
            continue;
        }
        unsigned index;
        char name[192];
        char state[32];
        char verified[32];
        const int fields = sscanf(line, "wf_opt_fn: %u %191s %31s %31s", &index, name, state, verified);
        check(fields >= 3, line);
        if (!index && expected)
        {
            ++unit;
            expected = 0;
        }
        if (pending && driver < Stock)
        {
            check(unit && unit % Stock == 0, line);
            driver = Stock;
            unit = 0;
            position = 0;
        }
        check(index == expected++, line);
        if (driver < Stock)
        {
            check(fields == 3 ? !strcmp(state, "unused") : !strcmp(state, "optimized") && !strcmp(verified, "verified"), line);
            ++position;
            continue;
        }
        check(pending && id == index && tokens && repeat <= 1 && eligible <= 1, line);
        pending = 0;
        if (position == count)
        {
            ++driver;
            unit = 0;
            position = 0;
        }
        check(driver < Drivers && position < MaxFunctions, line);
        Entry* const e = &entries[position++];
        if (driver == Stock)
        {
            strcpy(e->name, name);
            e->tokens = tokens;
            e->repeat = repeat;
            e->unit = unit;
            e->index = index;
        }
        check(!strcmp(e->name,name) && e->tokens == tokens && e->repeat == repeat && e->unit == unit && e->index == index, line);
        const int optimized = !strcmp(state, "optimized");
        const int cold = !strcmp(state, "O0");
        check((optimized && fields == 4 && !strcmp(verified, "verified") && eligible) ||
              (cold && !eligible) || !strcmp(state, "unused"), line);
        e->outcome[driver - Stock] = optimized ? '+' : cold ? '-' : '.';
        e->eligible |= eligible << (driver - Stock);
    }
    check(!ferror(stdin) && driver == Drivers - 1 && position == count && !pending, "end");
    for (unsigned i = 0; i < count; ++i)
    {
        const Entry* const e = &entries[i];
#ifdef BUSTER_FOLLOW
        check(e->eligible || (!e->repeat && e->tokens >= 1024), e->name);
#else
        const unsigned mask = e->repeat || (e->eligible & 2) ? 63 :
                              33 + 4*(e->tokens <= 64) + 8*(e->tokens <= 160) + 16*(e->tokens <= 352);
        check(e->eligible == mask, e->name);
#endif
        printf("%u\t%u\t%s\t%u\t%u\t%u\t%s\n", e->unit, e->index, e->name, e->tokens, e->repeat, e->eligible, e->outcome);
    }
    check(!ferror(stdout) && fflush(stdout) == 0, "output");
    return 0;
}
