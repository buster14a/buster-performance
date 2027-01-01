// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Position diagnostic only. Reuse the pinned copy, launch and cleanup code.
// With one arm, collect selects slot zero (a00, called t4p in receipts).
// Its bytes are t7s throughout. One set of four copies serves all three lists.
#define main original_capture
#include "capture.c"
#undef main

static void prepare_position(Job* job, int block, int pad)
{
    char dir[] = "/dev/shm/wf7187-units.XXXXXXXX";
    check(mkdtemp(dir) != NULL, "position directory");
    memcpy(job->dir, dir, sizeof(dir));
    job->arms = 1;
    char path[BUSTER_PATH];
    int n = snprintf(path, sizeof(path), "raw/position-%d.log", pad);
    format_path(path, sizeof(path), n);
    job->log = fopen(path, "wxe");
    check(job->log != NULL, path);
    n = snprintf(job->out, sizeof(job->out), "%s/tmp.o", dir);
    format_path(job->out, sizeof(job->out), n);
    fprintf(job->log, "# position %d O0 pad %d %s\n", block, pad, dir);
    for (int k = 0; k < BUSTER_COPIES; k += 1)
    {
        copy_program(job->log, dir, 0, k, pad, job->exe[0][k]);
    }
}

static void visit(Job* job, const char* root, int sample, int pad, int length, char kind)
{
    Group group = { 0 };
    group.pad = pad;
    group.count = kind == 'S' ? 1 : length;
    int n = snprintf(group.list, sizeof(group.list), "%c0-%d", kind == 'S' ? 's' : kind, pad);
    format_path(group.list, sizeof(group.list), n);
    n = snprintf(job->list, sizeof(job->list), "%s/lists/%s", root, group.list);
    format_path(job->list, sizeof(job->list), n);
    digest("lists.sha256", group.list, job->hash);
    snprintf(job->count, sizeof(job->count), "%d", group.count);
    fprintf(job->log, "# list %s %d %s\n", group.list, group.count, job->hash);
    collect(job, &group, sample);
}

int main(int argc, char** argv)
{
    check(argc == 2, "usage: position INDEX");
    char* end = NULL;
    long id = strtol(argv[1], &end, 10);
    check(end != argv[1] && !*end && id >= 0 && id < 30, "position index");
    const char* held = getenv("BUSTER_9700X_HELD");
    check(held && !strcmp(held, "1"), "requires exclusive.sh");
    cpu_set_t cpus;
    check(!sched_getaffinity(0, sizeof(cpus), &cpus) && CPU_COUNT(&cpus) == 1 && CPU_ISSET(2, &cpus), "CPU 2");
    char root[BUSTER_PATH];
    check(getcwd(root, sizeof(root)) && strlen(root) == 53, "need a 53-byte stage path");
    check(!atexit(cleanup), "cleanup");
    static const char* const order[] = { "SFL", "SLF", "FSL", "FLS", "LSF", "LFS" };
    static const int pads[] = { 0, 3168, 3696 };
    static const int lengths[] = { 23, 25, 28 };
    for (int i = 0; i < 3; i += 1)
    {
        prepare_position(&jobs[i], (int)id, pads[i]);
    }
    for (int sample = 0; sample < BUSTER_REPEATS; sample += 1)
    {
        const char* sequence = order[(id + sample) % 6];
        for (int i = 0; i < 3; i += 1)
        {
            for (int j = 0; j < 3; j += 1)
            {
                visit(&jobs[i], root, sample, pads[i], lengths[i], sequence[j]);
            }
        }
    }
    for (int i = 0; i < 3; i += 1)
    {
        Group total = { .list = "S+F+L", .pad = pads[i], .count = 1 + 2 * lengths[i] };
        finish(&jobs[i], &total);
    }
    check(!fflush(stdout), "flush");
    return 0;
}
