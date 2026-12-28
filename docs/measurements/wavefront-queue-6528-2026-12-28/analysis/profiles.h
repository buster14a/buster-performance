// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Frozen service traces. These are costs and outcomes for counterfactual
// workloads, never receipts. No missing or malformed set is a workload.
#pragma once
#include "table.h"

#define BUSTER_PROFILES 40
#define BUSTER_CLASSES 4
#define BUSTER_JOBS 512
#define BUSTER_OUTSIDE 1024
#define BUSTER_CAP 8192
#define BUSTER_NEVER INT64_MAX
#define BUSTER_CC_FULL 0
#define BUSTER_OPT_FULL 1
#define BUSTER_CC_SUB 2
#define BUSTER_OPT_SUB 3

typedef struct Cell Cell;
struct Cell
{
    int index;
    Tick begin;
    Tick end;
};

typedef struct Turn Turn;
struct Turn
{
    int first;
    int limit;
    Tick verify;
    Tick held;
    bool failed;
};

typedef struct Profile Profile;
struct Profile
{
    char id[17];
    char group[16];
    int lane;
    int first_pass;
    int outcome;
    int ncell;
    int nturn;
    Cell cells[BUSTER_CELLS];
    Turn turns[BUSTER_TURNS];
};

static Profile profiles[BUSTER_PROFILES];
static int nprofile;

static int lane_of(const char* driver, int corpora)
{
    BUSTER_CHECK((same(driver, "cc") || same(driver, "opt")) && corpora > 0 && corpora <= 8);
    return (corpora == 8 ? 0 : 2) + same(driver, "opt");
}

static const Profile* by_id(const char* id)
{
    int i = 0;
    while (i < nprofile && !same(profiles[i].id, id))
    {
        i++;
    }
    BUSTER_CHECK(i < nprofile);
    return &profiles[i];
}

static void load_profiles(void)
{
    int totals[BUSTER_PROFILES] = { 0 };
    int turns[BUSTER_PROFILES] = { 0 };
    Table a;
    FILE* file = open_table(&a, "inputs/audit.tsv");
    BUSTER_CHECK(next_row(&a, file) && a.n == 16);
    while (next_row(&a, file))
    {
        char** f = a.f;
        BUSTER_CHECK(a.n == 16 && hex_id(f[0], 16));
        const int result = count(f[4], 3);
        if (result == 3)
        {
            BUSTER_CHECK(same(f[8], "0"));
            continue;
        }
        BUSTER_CHECK(nprofile < BUSTER_PROFILES && result < 2 && !number(f[12]));
        Profile* p = &profiles[nprofile];
        for (int i = 0; i < nprofile; i++)
        {
            BUSTER_CHECK(!same(profiles[i].id, f[0]));
        }
        strcpy(p->id, f[0]);
        BUSTER_CHECK(strlen(f[1]) < sizeof(p->group));
        strcpy(p->group, f[1]);
        p->outcome = result;
        p->first_pass = 8 * count(f[3], 8);
        p->lane = lane_of(f[2], p->first_pass / 8);
        totals[nprofile] = count(f[5], BUSTER_CELLS);
        turns[nprofile] = count(f[8], BUSTER_TURNS);
        BUSTER_CHECK(p->first_pass + count(f[7], p->first_pass) == totals[nprofile] && turns[nprofile] > 0);
        nprofile++;
    }
    BUSTER_CHECK(nprofile == 31);
    Table t;
    file = open_table(&t, "inputs/profiles.tsv");
    int i = 0;
    while (next_row(&t, file))
    {
        char** f = t.f;
        BUSTER_CHECK(i < nprofile && t.n >= 9);
        Profile* p = &profiles[i];
        BUSTER_CHECK(same(p->id, f[0]) && same(p->group, f[1]) && lane_of(f[2], count(f[3], 8)) == p->lane);
        BUSTER_CHECK(8 * number(f[3]) == p->first_pass && p->outcome == count(f[4], 1));
        BUSTER_CHECK(p->nturn < turns[i] && count(f[5], BUSTER_TURNS) == p->nturn + 1);
        Turn* h = &p->turns[p->nturn++];
        h->first = p->ncell;
        h->verify = number(f[6]);
        h->held = number(f[7]);
        h->limit = p->ncell + count(f[8], BUSTER_CELLS);
        BUSTER_CHECK(h->limit > p->ncell && h->limit <= totals[i] && t.n == 9 + 3 * (h->limit - p->ncell));
        BUSTER_CHECK(h->verify > 0 && h->held > h->verify && h->held <= 120 * BUSTER_S);
        Tick cursor = h->verify;
        for (int j = 9; j < t.n; j += 3)
        {
            Cell* c = &p->cells[p->ncell];
            c->index = count(f[j], 2 * p->first_pass - 1);
            c->begin = number(f[j + 1]);
            c->end = number(f[j + 2]);
            BUSTER_CHECK(p->ncell < p->first_pass ? c->index == p->ncell : c->index > c[-1].index);
            BUSTER_CHECK(c->begin >= cursor && c->end > c->begin && c->end <= h->held);
            cursor = c->end;
            p->ncell++;
        }
        if (p->nturn == turns[i])
        {
            BUSTER_CHECK(p->ncell == totals[i]);
            i++;
        }
    }
    BUSTER_CHECK(i == nprofile);
}
