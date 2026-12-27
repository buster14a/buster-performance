// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Optional hook margin. The hook's waiting-file lifetime, grant and
// polling/settling are separate. GitHub time is for cross-checks only.
#define main metrics_main
#include "metrics.c"
#undef main

#define BUSTER_LIMIT_CI 4096
typedef long long Tick;
typedef struct
{
    Tick waiting, pid, ready, done;
    int row;
} Hook;

typedef struct
{
    long long run, job;
    double begin, end;
    char outcome[32];
} Job;

static Job jobs[BUSTER_LIMIT_CI];
static Hook hooks[BUSTER_LIMIT_CI];
static int n, njobs;
static Tick origin, wall[2048], ticks[2048];
static int anchors;

static void clock_map(void)
{
    FILE* f = fopen("trace", "r");
    char line[8192];
    check(f != NULL);
    while (fgets(line, sizeof(line), f))
    {
        Tick t, v;
        if (sscanf(line, "0 origin %lld", &v) == 1)
        {
            origin = v;
        }
        else if (sscanf(line, "%lld time %lld", &t, &v) == 2)
        {
            check(anchors < 2048 && (!anchors || t > ticks[anchors - 1]));
            wall[anchors] = v;
            ticks[anchors++] = t;
        }
    }
    check(anchors > 1 && origin && !ferror(f) && !fclose(f));
}

static double epoch(Tick t)
{
    int j = 1;
    while (j < anchors && ticks[j] < t)
    {
        j++;
    }
    check(j < anchors && t >= ticks[0]);
    const double ratio = (double)(t - ticks[j - 1]) / (double)(ticks[j] - ticks[j - 1]);
    return (wall[j - 1] + ratio * (wall[j] - wall[j - 1])) * 1e-9;
}

static void read_jobs(void)
{
    FILE* f = fopen("jobs.tsv", "r");
    char line[512];
    check(f && fgets(line, sizeof(line), f));
    while (fgets(line, sizeof(line), f))
    {
        check(njobs < BUSTER_LIMIT_CI);
        Job* job = jobs + njobs++;
        check(sscanf(line, "%lld %lld %lf %lf %31s", &job->run, &job->job, &job->begin, &job->end, job->outcome) == 5);
        check(job->begin <= job->end);
    }
    check(!ferror(f) && !fclose(f));
}

static void read_hook(Tick stop)
{
    FILE* f = fopen("edges", "r");
    char line[512], tag[32];
    Tick offset = 0;
    check(f != NULL);
    while (fgets(line, sizeof(line), f))
    {
        Tick t, v;
        check(sscanf(line, "%lld %31s", &t, tag) == 2);
        if (sscanf(line, "0 origin %lld", &v) == 1)
        {
            offset = v - origin;
        }
        t += offset;
        if (t <= 0 || t >= stop)
        {
            continue;
        }
        if (!strcmp(tag, "ci-waiting+"))
        {
            check(++n < BUSTER_LIMIT_CI);
            hooks[n].waiting = t;
        }
        else if (n && !strcmp(tag, "ci.pid+"))
        {
            hooks[n].pid = t;
        }
        else if (n && !strcmp(tag, "ci-waiting-"))
        {
            hooks[n].ready = t;
        }
        else if (n && !strcmp(tag, "ci.pid-") && hooks[n].pid && !hooks[n].done)
        {
            hooks[n].done = t;
        }
    }
    check(!ferror(f) && !fclose(f));
    for (int j = 1; j <= n; j++)
    {
        const double t = hooks[j].pid * 1e-9;
        for (int i = 0; t && i < count; i++)
        {
            if (h[i].kind == 'I' && h[i].start >= t - 0.000001 && h[i].start <= t + 0.25)
            {
                check(!hooks[j].row);
                hooks[j].row = i + 1;
            }
        }
    }
}

static double time_or_missing(Tick t)
{
    return t ? 1e-9 * t : -1;
}

static void show(const Hook* c)
{
    const double timestamp = epoch(c->waiting);
    const double done = c->done ? epoch(c->done) : timestamp;
    Job* match = NULL;
    int candidates = 0;
    for (int i = 0; i < njobs; i++)
    {
        // API resolution is one second. No nearest-neighbour or name match.
        if (jobs[i].begin <= timestamp + 1.0 && done <= jobs[i].end + 2.0)
        {
            match = jobs + i;
            candidates++;
        }
    }
    match = candidates == 1 ? match : NULL;
    const Hold* r = c->row ? h + c->row - 1 : NULL;
    const double span = r && r->settle > 0 ? r->minus - 1e-9 * c->waiting : -1;
    const bool bracket = r && known(r, false);
    const double upper = bracket ? fmin(r->hi, 1e-9 * (c->pid - c->waiting)) : -1;
    const double lower = bracket ? r->lo : -1;
    check(!bracket || (upper >= lower && (!c->ready || c->ready >= c->pid)));
    printf("%d\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.3f\t%.3f\t%d\t%lld\t%lld\t%s\n",
           c->row, time_or_missing(c->waiting), time_or_missing(c->pid), time_or_missing(c->ready), time_or_missing(c->done),
           span, lower, upper, bracket && span > 0 ? fmax(0, span - upper) : -1, bracket && span > 0 ? span - lower : -1, r ? r->settle : -1,
           timestamp, c->done ? done : -1, candidates, match ? match->run : 0, match ? match->job : 0, match ? match->outcome : "-");
}

int main(int argc, char** argv)
{
    check(argc == 2);
    load();
    clock_map();
    read_jobs();
    read_hook(strtoll(argv[1], NULL, 10) * 1000000000LL);
    puts("turn\twaiting_s\tpid_s\tpoll_end_s\tdone_s\tto_settled_s\twait_lo\twait_hi\tnonwait_lo\tnonwait_hi\tsettle_s\twaiting_utc\tdone_utc\tcandidates\trun\tjob\tresult");
    for (int j = 1; j <= n; j++)
    {
        show(&hooks[j]);
    }
    return fflush(stdout) ? 2 : 0;
}
