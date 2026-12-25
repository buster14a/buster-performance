// Counters of a small link on one lane: hpc LINE SECONDS SEED BINARY... Each round runs every binary once in a new order, after a
// 4 ms pause, on CPU 2 while this process waits on CPU 5. Fresh copies every ten rounds. Prints one line for each run.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sched.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <linux/perf_event.h>
#define SETS 3
#define EVENTS 5
typedef struct { uint32_t type; uint64_t config; int user, kernel; } Event;
#define RAW(e, u) (((uint64_t)(e) & 0xff) | ((uint64_t)(u) << 8))
static const Event sets[SETS][EVENTS] = {
    { { 0, 0, 1, 0 }, { 0, 0, 0, 1 }, { 0, 1, 1, 0 }, { 0, 1, 0, 1 }, { 0, 5, 1, 1 } },
    { { 0, 0, 1, 0 }, { 0, 0, 0, 1 }, { 4, RAW(0x64, 0x01), 1, 1 }, { 4, RAW(0x64, 0x08), 1, 1 }, { 0, 5, 1, 0 } },
    { { 0, 0, 1, 0 }, { 0, 0, 0, 1 }, { 4, RAW(0x85, 0x0f), 1, 1 }, { 4, RAW(0x45, 0xf0), 1, 1 }, { 4, RAW(0x84, 0x00), 1, 1 } },
};
static uint64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000ull + t.tv_nsec; }
static uint64_t rnd; static uint32_t below(uint32_t n) { rnd ^= rnd << 13; rnd ^= rnd >> 7; rnd ^= rnd << 17; return (uint32_t)((rnd >> 32) % n); }
static void shuffle(int* o, int n) { for (int i = 0; i < n; i++) { int j = below(i + 1); o[i] = o[j]; o[j] = i; } }
static void pin(int cpu) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(cpu, &s); if (sched_setaffinity(0, sizeof s, &s)) { perror("pin"); exit(1); } }
static void copy(const char* from, const char* to) { int a = open(from, O_RDONLY), b = open(to, O_WRONLY | O_CREAT | O_EXCL, 0755); static char buf[1 << 20]; ssize_t n; if (a < 0 || b < 0) { perror(from); exit(1); } while ((n = read(a, buf, sizeof buf)) > 0) if (write(b, buf, n) != n) exit(1); close(a); close(b); }
int main(int argc, char** argv)
{
    int n = argc - 4; char** bin = argv + 4; rnd = strtoull(argv[3], 0, 0) * 0x9E3779B97F4A7C15ull | 1;
    char* words[128]; int count = 2, out = 0; FILE* f = fopen(argv[1], "r"); char* l = NULL; size_t cap = 0; ssize_t len;
    words[1] = "--lanes=1";
    while ((len = getline(&l, &cap, f)) > 0) { if (l[len - 1] == '\n') l[len - 1] = 0; if (!strcmp(l, "@OUT@")) out = count; words[count++] = strdup(l); }
    words[count] = NULL;
    char room[] = "/dev/shm/hpc-XXXXXX"; if (!mkdtemp(room)) return 1;
    char files[4][64], copies[32][64]; for (int i = 0; i < 4; i++) sprintf(files[i], "%s/out-%d", room, i); for (int i = 0; i < n; i++) sprintf(copies[i], "%s/buster-ld-%02d", room, i);
    pin(5); uint64_t start = now(), end = start + strtoull(argv[2], 0, 0) * 1000000000ull; int order[32];
    for (int round = -2; now() < end; round++)
    {
        if (round == -2 || round % 10 == 0) { for (int i = 0; i < n; i++) unlink(copies[i]); shuffle(order, n); for (int i = 0; i < n; i++) copy(bin[order[i]], copies[order[i]]); }
        shuffle(order, n); const Event* set = sets[(round + 3) % SETS];
        for (int slot = 0; slot < n; slot++)
        {
            int run = order[slot]; words[0] = copies[run]; words[out] = files[slot % 4]; struct timespec p = { 0, 4000000 }; nanosleep(&p, 0);
            int gate[2]; if (pipe2(gate, O_CLOEXEC)) return 1; pid_t pid = fork();
            if (!pid) { pin(2); char c; if (read(gate[0], &c, 1) != 1) _exit(8); execv(words[0], words); _exit(9); }
            int fd[EVENTS]; for (int e = 0; e < EVENTS; e++) { struct perf_event_attr a = { .type = set[e].type, .size = sizeof a, .config = set[e].config, .disabled = 1, .enable_on_exec = 1, .inherit = 1, .exclude_user = !set[e].user, .exclude_kernel = !set[e].kernel, .exclude_hv = 1, .read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING }; fd[e] = syscall(SYS_perf_event_open, &a, pid, -1, -1, PERF_FLAG_FD_CLOEXEC); if (fd[e] < 0) { perror("perf"); return 1; } }
            uint64_t t0 = now(); if (write(gate[1], "x", 1) != 1) return 1; int st; struct rusage u; wait4(pid, &st, 0, &u); uint64_t t1 = now(); close(gate[0]); close(gate[1]);
            if (st) { fprintf(stderr, "status %x\n", st); return 1; }
            if (round >= 0) printf("%d %d %d %llu %ld", round, (round + 3) % SETS, run, (unsigned long long)(t1 - t0), u.ru_minflt);
            for (int e = 0; e < EVENTS; e++) { uint64_t v[3]; if (read(fd[e], v, 24) != 24) return 1; close(fd[e]); if (v[1] != v[2]) { fprintf(stderr, "multiplexed\n"); return 1; } if (round >= 0) printf(" %llu", (unsigned long long)v[0]); }
            if (round >= 0) printf("\n");
        }
    }
    for (int i = 0; i < n; i++) unlink(copies[i]); for (int i = 0; i < 4; i++) unlink(files[i]); rmdir(room);
    return 0;
}
