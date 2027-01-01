// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Adapted from the uninstrumented f9debacd24 launcher. Each round visits
// every list before advancing. Each list has a separate set of tmpfs copies.
#define _GNU_SOURCE
#include "screen.h"
#include <errno.h>
#include <sched.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static void run(char* const args[], FILE* out, FILE* err)
{
    char* const env[] = {
        "PATH=/usr/bin:/bin",
        "LC_ALL=C",
        "SOURCE_DATE_EPOCH=1700000000",
        NULL,
    };
    check(!fflush(out) && !fflush(err), "flush");
    pid_t pid = fork();
    check(pid >= 0, "fork");
    if (pid == 0)
    {
        if (dup2(fileno(out), STDOUT_FILENO) >= 0 && dup2(fileno(err), STDERR_FILENO) >= 0)
        {
            execve(args[0], args, env);
        }
        _exit(127);
    }
    int status;
    pid_t done;
    do
    {
        done = waitpid(pid, &status, 0);
    }
    while (done < 0 && errno == EINTR);
    check(done == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0, args[0]);
}

static void copy_program(FILE* log, const char* dir, int arm, int copy, int pad, char* dest)
{
    char key[BUSTER_PATH];
    image_name(key, arm, pad);
    char source[BUSTER_PATH];
    int n = snprintf(source, sizeof(source), "bins/%s", key);
    format_path(source, sizeof(source), n);
    n = snprintf(dest, BUSTER_PATH, "%s/a%02dc%02d", dir, arm, copy);
    format_path(dest, BUSTER_PATH, n);
    char* const cp[] = {
        "/usr/bin/cp",
        "--reflink=never",
        source,
        dest,
        NULL,
    };
    run(cp, stdout, stderr);
    struct stat st;
    check(!lstat(dest, &st) && S_ISREG(st.st_mode) && st.st_nlink == 1 && (st.st_mode & 0111), dest);

    FILE* hash = tmpfile();
    check(hash != NULL, "temporary hash");
    char* const sum[] = {
        "/usr/bin/sha256sum",
        dest,
        NULL,
    };
    run(sum, hash, stderr);
    rewind(hash);
    char expected[BUSTER_HEX];
    digest(manifests[arm], key, expected);
    char actual[BUSTER_HEX];
    check(fscanf(hash, "%64s", actual) == 1 && !strcmp(actual, expected) && !fclose(hash), "copy digest");
    fprintf(log, "# copy %s %d %llu %s\n", names[arm], copy, (unsigned long long)st.st_ino, actual);
}

typedef struct Job Job;
struct Job
{
    FILE* log;
    char dir[BUSTER_PATH];
    char list[BUSTER_PATH];
    char out[BUSTER_PATH];
    int arms;
    char count[16];
    char hash[BUSTER_HEX];
    char exe[BUSTER_ARMS][BUSTER_COPIES][BUSTER_PATH];
};

static Job jobs[BUSTER_GROUPS];

static void cleanup(void)
{
    for (int i = 0; i < BUSTER_GROUPS; i += 1)
    {
        Job* job = &jobs[i];
        if (job->dir[0])
        {
            for (int a = 0; a < job->arms; a += 1)
            {
                for (int k = 0; k < BUSTER_COPIES; k += 1)
                {
                    if (job->exe[a][k][0])
                    {
                        unlink(job->exe[a][k]);
                    }
                }
            }
            unlink(job->out);
            rmdir(job->dir);
        }
    }
}

static void prepare(Job* job, const char* root, int block, const Group* group)
{
    char dir[] = "/dev/shm/wf7187-units.XXXXXXXX";
    check(mkdtemp(dir) != NULL, "executable copies");
    memcpy(job->dir, dir, sizeof(dir));
    char path[BUSTER_PATH];
    log_name(path, block, group);
    job->log = fopen(path, "wxe");
    check(job->log != NULL, path);
    int n = snprintf(job->list, sizeof(job->list), "%s/lists/%s", root, group->list);
    format_path(job->list, sizeof(job->list), n);
    n = snprintf(job->out, sizeof(job->out), "%s/tmp.o", dir);
    format_path(job->out, sizeof(job->out), n);
    snprintf(job->count, sizeof(job->count), "%d", group->count);
    job->arms = arm_count(block);
    digest("lists.sha256", group->list, job->hash);
    fprintf(job->log, "# block %d O%d pad %d list %s %d %s %s\n", block, group->level, group->pad, group->list, group->count, job->hash, dir);
    for (int a = 0; a < job->arms; a += 1)
    {
        for (int k = 0; k < BUSTER_COPIES; k += 1)
        {
            copy_program(job->log, dir, a, k, group->pad, job->exe[a][k]);
        }
    }
}

static void collect(Job* job, const Group* group, int sample)
{
    // The seven-program block pairs each order with its reverse.
    // The six-program block preserves the f9debacd24 rotation schedule.
    int cycle = sample / BUSTER_COPIES;
    int row = sample % BUSTER_COPIES;
    int copy = (cycle + row) % BUSTER_COPIES;
    const char* offsets = "015243";
    int rotation = cycle + ("0134"[copy] - '0');
    if (job->arms == 7)
    {
        offsets = copy % 2 ? "4352610" : "0162534";
        rotation = cycle + copy;
    }
    for (int pos = 0; pos < job->arms; pos += 1)
    {
        int a = (rotation + offsets[pos] - '0') % job->arms;
        fprintf(job->log, "# slot %d %d %d %s %d\n", cycle, row, pos, names[a], copy);
        char* const command[] = {
            "tools/fault-child",
            "--bin",
            job->exe[a][copy],
            "--list",
            job->list,
            "--expect-list-sha256",
            job->hash,
            "--expect-count",
            job->count,
            "--out",
            job->out,
            "--prefix",
            group->level ? "E2" : "00",
            "--pad-ptrs",
            group->level ? "1" : "2",
            "--pad-bytes",
            "40",
            "--verify",
            "--report-rusage",
            NULL,
        };
        FILE* receipt = tmpfile();
        check(receipt != NULL, "temporary receipt");
        run(command, job->log, receipt);
        rewind(receipt);
        char line[BUSTER_LINE];
        while (fgets(line, sizeof(line), receipt))
        {
            check(fputs(line, job->log) >= 0, "write receipt");
        }
        check(!ferror(receipt) && !fclose(receipt) && !ferror(job->log), "read receipt");
    }
}

static void finish(Job* job, const Group* group)
{
    int children = job->arms * BUSTER_REPEATS * group->count;
    fprintf(job->log, "# end %d\n", children);
    check(!fclose(job->log), "finish log");
    for (int a = 0; a < job->arms; a += 1)
    {
        for (int k = 0; k < BUSTER_COPIES; k += 1)
        {
            check(!unlink(job->exe[a][k]), "unlink copy");
            job->exe[a][k][0] = 0;
        }
    }
    check(!rmdir(job->dir), "unexpected leftover");
    job->dir[0] = 0;
    printf("recorded %s at O%d pad %d, %d children\n", group->list, group->level, group->pad, children);
}

int main(int argc, char** argv)
{
    check(argc == 2, "usage: capture BLOCK");
    int block = block_id(argv[1]);
    const char* held = getenv("BUSTER_9700X_HELD");
    check(held && *held, "requires exclusive.sh");
    cpu_set_t cpus;
    check(!sched_getaffinity(0, sizeof(cpus), &cpus) && CPU_COUNT(&cpus) == 1 && CPU_ISSET(2, &cpus), "CPU 2");
    char root[BUSTER_PATH];
    check(getcwd(root, sizeof(root)) && strlen(root) == 53, "need a 53-byte stage path");
    Group batch[BUSTER_GROUPS] = { 0 };
    int count = groups(block, batch);
    check(!atexit(cleanup), "cleanup");
    for (int i = 0; i < count; i += 1)
    {
        prepare(&jobs[i], root, block, &batch[i]);
    }
    for (int sample = 0; sample < BUSTER_REPEATS; sample += 1)
    {
        for (int i = 0; i < count; i += 1)
        {
            collect(&jobs[i], &batch[i], sample);
        }
    }
    for (int i = 0; i < count; i += 1)
    {
        finish(&jobs[i], &batch[i]);
    }
    check(!fflush(stdout), "flush");
    return 0;
}
