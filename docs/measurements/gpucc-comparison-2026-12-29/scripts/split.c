// split ROUNDS FILE: times builds that are split over processes. FILE has a line an arm, fields separated by tabs:
//   NAME  DIRECTORY  OUTPUT_DIRECTORY  COMMAND [COMMAND...]     (words of a command separated by one space)
// Command k is pinned to CPU k, a single one to CPU 2; a name starting with '*' is not pinned (a job runner inside).
// Before each run OUTPUT_DIRECTORY is emptied, outside the timing. Wall time runs from before the first start to the last end.
// Round 0 isn't printed. The arms' order is drawn anew each round. A row: round arm wall_us cpu_us maxrss_kib_sum status
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { MAX_ARMS = 128, MAX_CMDS = 16, MAX_WORDS = 256 };
typedef struct Arm { char *name, *dir, *out; char *words[MAX_CMDS][MAX_WORDS]; int cmds; } Arm;
static Arm arms[MAX_ARMS];

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3; }

static void empty(const char *path)
{
    DIR *d = opendir(path);
    if (!d) { perror(path); exit(2); }
    for (struct dirent *e; (e = readdir(d));) if (e->d_name[0] != '.') unlinkat(dirfd(d), e->d_name, 0);
    closedir(d);
}

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    int rounds = atoi(argv[1]), n = 0;
    FILE *f = fopen(argv[2], "r");
    char *line = NULL; size_t cap = 0;
    while (f && getline(&line, &cap, f) > 0 && n < MAX_ARMS)
    {
        line[strcspn(line, "\n")] = 0;
        if (!line[0]) continue;
        char *copy = strdup(line);
        Arm *a = &arms[n++];
        a->name = strsep(&copy, "\t"); a->dir = strsep(&copy, "\t"); a->out = strsep(&copy, "\t");
        for (char *c; copy && (c = strsep(&copy, "\t"));)
        {
            int w = 0;
            for (char *t; (t = strsep(&c, " "));) if (*t) a->words[a->cmds][w++] = t;
            a->words[a->cmds++][w] = NULL;
        }
    }
    int null = open("/dev/null", O_WRONLY | O_CLOEXEC);
    srand(12345);
    for (int r = 0; r <= rounds; ++r)
    {
        int order[MAX_ARMS];
        for (int i = 0; i < n; ++i) order[i] = i;
        for (int i = n - 1; i > 0; --i) { int j = rand() % (i + 1), t = order[i]; order[i] = order[j]; order[j] = t; }
        for (int i = 0; i < n; ++i)
        {
            Arm *a = &arms[order[i]];
            empty(a->out);
            if (chdir(a->dir)) { perror(a->dir); return 2; }
            int status = 0; long rss = 0; double cpu = 0;
            double t0 = now();
            for (int k = 0; k < a->cmds; ++k)
            {
                cpu_set_t s; CPU_ZERO(&s); CPU_SET(a->cmds == 1 ? 2 : k, &s);
                pid_t p = vfork();
                if (p == 0)
                {
                    if (a->name[0] != '*') sched_setaffinity(0, sizeof s, &s);
                    dup2(null, 1);
                    execv(a->words[k][0], a->words[k]);
                    _exit(127);
                }
            }
            for (int k = 0; k < a->cmds; ++k)
            {
                int ws; struct rusage u;
                while (wait4(-1, &ws, 0, &u) < 0 && errno == EINTR) {}
                status |= ws; rss += u.ru_maxrss;
                cpu += (double)(u.ru_utime.tv_sec + u.ru_stime.tv_sec) * 1e6 + (double)(u.ru_utime.tv_usec + u.ru_stime.tv_usec);
            }
            double wall = now() - t0;
            if (status) { fprintf(stderr, "FAILED %s status %d\n", a->name, status); return 1; }
            if (r) printf("%d\t%s\t%.0f\t%.0f\t%ld\t%d\n", r, a->name, wall, cpu, rss, status);
        }
    }
    return 0;
}
