// arms.c: runs arms in turn and times each from its first start to its last exit (buster14a/buster#6703).
//   arms ROUNDS OUT MODE ARMFILE...     MODE: wall (no counters on the arms), count (with them), proof (who may run where)
// Before each run it puts the arm's tree into the arm's state, after each it compares every object with the reference's. The
// first round is a warm-up and isn't written. The order is rotated by round and reversed in odd rounds, as in qrun3.c of #5268,
// from which parts of this file come. Unlike there, every command's CPUs are given: one, or all of 0 to 7.
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/perf_event.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAXC 16
#define CPUS 16
typedef struct { _Alignas(64) uint64_t start_ns, first_ns, last_obj_ns, end_ns, fresh_ns; uint32_t units, fresh, steals, cpu; } LaneStamp;
typedef struct { uint64_t main_ns, plan_ns, threads_ns, done_ns; uint32_t lanes; LaneStamp lane[16]; } Stamps; // probe.c's
typedef struct { char* object; char* depfile; uint8_t* data; size_t size; } Unit;
typedef struct { char dir[512]; Unit* units; int n; char** dirs; int nd; } Work;
typedef struct { int cpu; char** argv; } Cmd;
typedef struct { char name[64]; char tree[512]; int state; int keepdeps, thp_off, every, stamps, mkdirs, ready; Work* work; int n; Cmd c[MAXC]; } Arm;
enum { FRESH, OVER, DIRS };

static void die(const char* w) { fprintf(stderr, "arms: %s: %s\n", w, strerror(errno)); exit(2); }
static uint64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec; }
static char** lines_of(const char* path, int* count)
{
    FILE* f = fopen(path, "r"); if (!f) die(path);
    size_t cap = 4096, n = 0, lc = 0; char** v = malloc(cap * sizeof *v); char* l = NULL; ssize_t r;
    while ((r = getline(&l, &lc, f)) > 0) { if (l[r - 1] == '\n') l[r - 1] = 0; if (n + 2 > cap) { cap *= 2; v = realloc(v, cap * sizeof *v); } v[n++] = strdup(l); }
    v[n] = NULL; fclose(f); free(l); if (count) *count = (int)n; return v;
}
static Work* work_of(const char* dir)
{
    static Work all[4]; static int n;
    for (int i = 0; i < n; i++) if (!strcmp(all[i].dir, dir)) return &all[i];
    Work* w = &all[n++]; snprintf(w->dir, sizeof w->dir, "%s", dir); char p[1100]; int k = 0;
    snprintf(p, sizeof p, "%s/units", dir); char** l = lines_of(p, &k); w->n = k; w->units = calloc((size_t)k, sizeof(Unit));
    for (int i = 0; i < k; i++)
    {
        Unit* u = &w->units[i]; u->object = strchr(l[i], '\t') + 1; u->depfile = malloc(strlen(u->object) + 3); sprintf(u->depfile, "%s.d", u->object);
        snprintf(p, sizeof p, "%s/ref/%s", dir, u->object); int fd = open(p, O_RDONLY); struct stat st; if (fd < 0 || fstat(fd, &st)) die(p);
        u->size = (size_t)st.st_size; u->data = malloc(u->size + 1); if (read(fd, u->data, u->size) != (ssize_t)u->size) die(p); close(fd);
    }
    snprintf(p, sizeof p, "%s/dirs", dir); w->dirs = lines_of(p, &w->nd); return w;
}

// The tree in the arm's state. Every file that a run may leave is named, so a tree with another one in it is an error.
static void prepare(Arm* a)
{
    if (chdir(a->tree)) die(a->tree);
    const char* logs[] = { ".ninja_log", ".ninja_deps", ".ninja_lock", ".buster_lock" };
    for (int i = 0; i < 4; i++) if (unlink(logs[i]) && errno != ENOENT) die(logs[i]);
    Work* w = a->work;
    if (a->state == OVER)
    {
        if (!a->ready)
        {
            for (int i = 0; i < w->nd; i++) if (mkdir(w->dirs[i], 0777) && errno != EEXIST) die(w->dirs[i]);
            for (int i = 0; i < w->n; i++) { int fd = open(w->units[i].object, O_WRONLY | O_CREAT | O_TRUNC, 0666); if (fd < 0 || write(fd, w->units[i].data, w->units[i].size) != (ssize_t)w->units[i].size) die(w->units[i].object); close(fd); }
        }
    }
    else
    {
        for (int i = 0; i < w->n; i++) { if (unlink(w->units[i].object) && errno != ENOENT) die(w->units[i].object); if (unlink(w->units[i].depfile) && errno != ENOENT) die(w->units[i].depfile); }
        for (int i = w->nd; i-- > 0;) if (rmdir(w->dirs[i]) && errno != ENOENT) die(w->dirs[i]);
        DIR* d = opendir("."); struct dirent* e; while ((e = readdir(d))) if (e->d_name[0] != '.' && strcmp(e->d_name, "build.ninja")) { fprintf(stderr, "arms: %s has %s\n", a->tree, e->d_name); exit(2); }
        closedir(d);
        if (a->state == DIRS) for (int i = 0; i < w->nd; i++) if (mkdir(w->dirs[i], 0777)) die(w->dirs[i]);
    }
    a->ready = 1; usleep(1500);
}
static void compare(Arm* a)
{
    static uint8_t buf[1 << 20]; Work* w = a->work; if (chdir(a->tree)) die(a->tree);
    for (int i = 0; i < w->n; i++)
    {
        const Unit* u = &w->units[i]; int fd = open(u->object, O_RDONLY); if (fd < 0) die(u->object);
        ssize_t r = read(fd, buf, sizeof buf); close(fd);
        if (r != (ssize_t)u->size || memcmp(buf, u->data, u->size)) { fprintf(stderr, "arms: %s: %s DIFFERS\n", a->name, u->object); exit(1); }
        if ((access(u->depfile, F_OK) == 0) != (a->keepdeps != 0)) { fprintf(stderr, "arms: %s: %s is %s\n", a->name, u->depfile, a->keepdeps ? "missing" : "left"); exit(1); }
    }
}

static int counter(uint32_t type, uint64_t cfg, int xk, int xu, pid_t pid, int cpu, int inherit)
{
    struct perf_event_attr a; memset(&a, 0, sizeof a); a.size = sizeof a; a.type = type; a.config = cfg; a.inherit = (unsigned)inherit; a.disabled = pid != -1;
    a.exclude_kernel = (unsigned)xk; a.exclude_user = (unsigned)xu; a.exclude_hv = 1; a.read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
    return (int)syscall(SYS_perf_event_open, &a, pid, cpu, -1, PERF_FLAG_FD_CLOEXEC);
}

// Proof: which processes and threads an arm has, and on which CPUs each may run.
static struct { char text[96]; int count; } seen[256]; static int nseen; static _Atomic int stop_look; static pid_t roots[MAXC]; static _Atomic int nroots;
static void note(const char* comm, const char* cpus)
{
    char t[96]; snprintf(t, sizeof t, "%.30s may use %.40s", comm, cpus);
    for (int i = 0; i < nseen; i++) if (!strcmp(seen[i].text, t)) { seen[i].count++; return; }
    if (nseen < 256) { snprintf(seen[nseen].text, sizeof seen[0].text, "%s", t); seen[nseen++].count = 1; }
}
static void look_at(int pid, int depth)
{
    char p[64], b[8192]; snprintf(p, sizeof p, "/proc/%d/task", pid); DIR* d = opendir(p); if (!d || depth > 6) { if (d) closedir(d); return; }
    struct dirent* e;
    while ((e = readdir(d)))
    {
        if (e->d_name[0] == '.') continue;
        char q[400]; snprintf(q, sizeof q, "/proc/%d/task/%.200s/status", pid, e->d_name); int fd = open(q, O_RDONLY); if (fd < 0) continue;
        ssize_t r = read(fd, b, sizeof b - 1); close(fd); if (r <= 0) continue; b[r] = 0;
        char comm[64] = "?", cpus[64] = "?"; sscanf(b, "Name:\t%63[^\n]", comm); char* c = strstr(b, "Cpus_allowed_list:"); if (c) sscanf(c, "Cpus_allowed_list:\t%63[^\n]", cpus);
        note(comm, cpus);
        snprintf(q, sizeof q, "/proc/%d/task/%.200s/children", pid, e->d_name); fd = open(q, O_RDONLY); if (fd < 0) continue;
        r = read(fd, b, sizeof b - 1); close(fd); if (r <= 0) continue; b[r] = 0;
        for (char* s = strtok(b, " "); s; ) { char* rest = strtok(NULL, ""); look_at(atoi(s), depth + 1); if (!rest) break; s = strtok(rest, " "); }
    }
    closedir(d);
}
static void* looker(void* x) { (void)x; while (!stop_look) for (int i = 0; i < nroots; i++) if (roots[i] > 0) look_at(roots[i], 0); return NULL; }

int main(int argc, char** argv)
{
    if (argc < 5) { fprintf(stderr, "arms ROUNDS OUT wall|count|proof ARMFILE...\n"); return 2; }
    int rounds = atoi(argv[1]), na = argc - 4, counted = !strcmp(argv[3], "count"), proof = !strcmp(argv[3], "proof");
    FILE* out = fopen(argv[2], "w"); if (!out) die(argv[2]);
    char lp[1024]; snprintf(lp, sizeof lp, "%s.lanes", argv[2]); FILE* lanes = fopen(lp, "w"); if (!lanes) die(lp);
    Arm* arms = calloc((size_t)na, sizeof *arms);
    for (int i = 0; i < na; i++)
    {
        FILE* f = fopen(argv[4 + i], "r"); if (!f) die(argv[4 + i]); char l[2048]; Arm* a = &arms[i]; a->every = 1;
        while (fgets(l, sizeof l, f))
        {
            l[strcspn(l, "\n")] = 0;
            if (!strncmp(l, "@name=", 6)) snprintf(a->name, sizeof a->name, "%.63s", l + 6);
            else if (!strncmp(l, "@work=", 6)) a->work = work_of(l + 6);
            else if (!strncmp(l, "@tree=", 6)) snprintf(a->tree, sizeof a->tree, "%.511s", l + 6);
            else if (!strncmp(l, "@state=", 7)) a->state = !strcmp(l + 7, "fresh") ? FRESH : !strcmp(l + 7, "over") ? OVER : !strcmp(l + 7, "dirs") ? DIRS : (die(l), 0);
            else if (!strcmp(l, "@keepdeps")) a->keepdeps = 1;
            else if (!strcmp(l, "@thp=off")) a->thp_off = 1;
            else if (!strcmp(l, "@mkdirs")) a->mkdirs = 1;
            else if (!strcmp(l, "@stamps")) a->stamps = 1;
            else if (!strncmp(l, "@every=", 7)) a->every = atoi(l + 7);
            else if (!strncmp(l, "@cmd=", 5)) { char cpu[16], af[1024]; Cmd* c = &a->c[a->n++]; if (sscanf(l + 5, "%15s %1023s", cpu, af) != 2) die(l); c->cpu = !strcmp(cpu, "all") ? -1 : atoi(cpu); c->argv = lines_of(af, NULL); }
            else if (l[0]) die(l);
        }
        fclose(f); if (!a->work || !a->n || !a->tree[0]) die("an arm without work, tree or command");
    }
    enum { NC = 5 }; int fds[NC]; memset(fds, -1, sizeof fds);
    if (counted)
    {
        const struct { uint32_t t; uint64_t c; int xk, xu; } want[NC] = { { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, 1, 0 }, { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, 0, 1 }, { PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, 1, 0 },
            { PERF_TYPE_SOFTWARE, PERF_COUNT_SW_PAGE_FAULTS, 0, 0 }, { PERF_TYPE_SOFTWARE, PERF_COUNT_SW_CONTEXT_SWITCHES, 0, 0 } };
        for (int i = 0; i < NC; i++) if ((fds[i] = counter(want[i].t, want[i].c, want[i].xk, want[i].xu, 0, -1, 1)) < 0) die("perf_event_open");
    }
    int cpu_fd[CPUS], cpus = 0; for (int c = 0; c < CPUS; c++) { cpu_fd[c] = counter(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, 0, 0, -1, c, 0); cpus += cpu_fd[c] >= 0; }
    if (!cpus) fprintf(stderr, "arms: no counters for each CPU here\n");
    int mem = memfd_create("stamps", 0); if (mem < 0 || ftruncate(mem, sizeof(Stamps))) die("memfd"); if (mem != 9) { if (dup2(mem, 9) != 9) die("dup2"); close(mem); mem = 9; }
    Stamps* st = mmap(NULL, sizeof *st, PROT_READ | PROT_WRITE, MAP_SHARED, mem, 0); int null = open("/dev/null", O_RDWR | O_CLOEXEC);
    fprintf(out, "round\tarm\twall_ms\tfirst_exit_ms\tcyc_u\tcyc_k\tins_u\tfaults\tcsw\trss_kb\trunning\tmain_ms\tplan_ms\tthreads_ms\tlast_obj_ms\tdone_ms\tfresh\tfresh_ms\tsteals");
    for (int c = 0; c < CPUS; c++) fprintf(out, "\tcpu%d", c);
    fprintf(out, "\n"); fprintf(lanes, "round\tarm\tlane\tstart_ms\tfirst_ms\tlast_obj_ms\tend_ms\tunits\tfresh\tfresh_ms\tsteals\n");
    for (int r = -1; r < rounds; r++) for (int k = 0; k < na; k++)
    {
        int at = r < 0 ? k : (r & 1) ? (na - 1 - k + r) % na : (k + r) % na; Arm* a = &arms[at];
        if (r >= 0 && r % a->every) continue;
        prepare(a); memset(st, 0, sizeof *st);
        uint64_t b[NC][3], e[NC][3], cb[CPUS][3], ce[CPUS][3]; memset(b, 0, sizeof b); memset(e, 0, sizeof e); memset(cb, 0, sizeof cb); memset(ce, 0, sizeof ce);
        for (int i = 0; i < NC && counted; i++) if (read(fds[i], b[i], 24) != 24) die("read");
        for (int c = 0; c < CPUS; c++) if (cpu_fd[c] >= 0 && read(cpu_fd[c], cb[c], 24) != 24) die("read");
        pthread_t look; if (proof) { stop_look = 0; nroots = 0; memset(roots, 0, sizeof roots); pthread_create(&look, NULL, looker, NULL); }
        for (int i = 0; i < NC && counted; i++) ioctl(fds[i], PERF_EVENT_IOC_ENABLE, 0);
        uint64_t t0 = now(), t1 = 0; pid_t p[MAXC];
        if (a->mkdirs && a->state == FRESH) for (int i = 0; i < a->work->nd; i++) if (mkdir(a->work->dirs[i], 0777)) die("mkdir");
        for (int i = 0; i < a->n; i++)
        {
            cpu_set_t s; CPU_ZERO(&s); if (a->c[i].cpu >= 0) CPU_SET(a->c[i].cpu, &s); else for (int c = 0; c < 8; c++) CPU_SET(c, &s);
            p[i] = vfork();
            if (p[i] == 0)
            {
                if (sched_setaffinity(0, sizeof s, &s) || prctl(PR_SET_THP_DISABLE, a->thp_off, 0, 0, 0) /* always: a vfork child changes its parent, too */ || dup2(null, 0) || dup2(null, 1) != 1 || (!a->stamps && close(9))) _exit(120);
                execv(a->c[i].argv[0], a->c[i].argv); _exit(127);
            }
            if (p[i] < 0) die("vfork");
            if (proof) { roots[i] = p[i]; nroots = i + 1; }
        }
        int bad = 0; long rss = 0;
        for (int i = 0; i < a->n; i++) { int s; struct rusage u; if (wait4(-1, &s, 0, &u) < 0) die("wait"); if (s) bad++; rss += u.ru_maxrss; if (!i) t1 = now(); }
        uint64_t t2 = now();
        for (int i = 0; i < NC && counted; i++) ioctl(fds[i], PERF_EVENT_IOC_DISABLE, 0);
        if (proof) { stop_look = 1; pthread_join(look, NULL); }
        for (int i = 0; i < NC && counted; i++) if (read(fds[i], e[i], 24) != 24) die("read");
        for (int c = 0; c < CPUS; c++) if (cpu_fd[c] >= 0 && read(cpu_fd[c], ce[c], 24) != 24) die("read");
        if (bad) { fprintf(stderr, "arms: %s: %d commands failed\n", a->name, bad); return 1; }
        compare(a);
        if (proof && r >= 0) { printf("%s:", a->name); for (int i = 0; i < nseen; i++) printf(" [%s, seen %d times]", seen[i].text, seen[i].count); printf("\n"); nseen = 0; continue; }
        if (r < 0) { nseen = 0; continue; }
        double run = 1; for (int i = 0; i < NC && counted; i++) { double en = (double)(e[i][1] - b[i][1]); if (en > 0 && (double)(e[i][2] - b[i][2]) / en < run) run = (double)(e[i][2] - b[i][2]) / en; }
        uint64_t last = 0, fresh_ns = 0; unsigned fresh = 0, steals = 0;
        #define MS(x) ((x) ? (double)((x) - t0) / 1e6 : 0.0)
        for (uint32_t i = 0; i < st->lanes; i++)
        {
            const LaneStamp* s = &st->lane[i]; if (s->last_obj_ns > last) last = s->last_obj_ns;
            fresh += s->fresh; fresh_ns += s->fresh_ns; steals += s->steals;
            fprintf(lanes, "%d\t%s\t%u\t%.4f\t%.4f\t%.4f\t%.4f\t%u\t%u\t%.4f\t%u\n", r, a->name, i, MS(s->start_ns), MS(s->first_ns), MS(s->last_obj_ns), MS(s->end_ns), s->units, s->fresh, (double)s->fresh_ns / 1e6, s->steals);
        }
        fprintf(out, "%d\t%s\t%.4f\t%.4f\t%llu\t%llu\t%llu\t%llu\t%llu\t%ld\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%u\t%.4f\t%u", r, a->name, (double)(t2 - t0) / 1e6, (double)(t1 - t0) / 1e6, (unsigned long long)(e[0][0] - b[0][0]), (unsigned long long)(e[1][0] - b[1][0]),
            (unsigned long long)(e[2][0] - b[2][0]), (unsigned long long)(e[3][0] - b[3][0]), (unsigned long long)(e[4][0] - b[4][0]), rss, run, MS(st->main_ns), MS(st->plan_ns), MS(st->threads_ns), MS(last), MS(st->done_ns), fresh, (double)fresh_ns / 1e6, steals);
        for (int c = 0; c < CPUS; c++) fprintf(out, "\t%llu", (unsigned long long)(ce[c][0] - cb[c][0]));
        fprintf(out, "\n");
    }
    fclose(out); fclose(lanes); return 0;
}
