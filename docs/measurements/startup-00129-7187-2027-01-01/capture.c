// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Launch the pinned Trial 4 wait4 probe, keeping its two streams and exact
// per-spawn receipts. The controller reads the entire block before advancing.
#define _GNU_SOURCE
#include "screen.h"
#include <errno.h>
#include <sched.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static void run(char* const args[], FILE* out, FILE* err)
{
    char* const env[] = { "PATH=/usr/bin:/bin", "LC_ALL=C", "SOURCE_DATE_EPOCH=1700000000", NULL };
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
    char* const cp[] = { "/usr/bin/cp", "--reflink=never", source, dest, NULL };
    run(cp, stdout, stderr);
    struct stat st;
    check(!lstat(dest, &st) && S_ISREG(st.st_mode) && st.st_nlink == 1 && (st.st_mode & 0111), dest);

    FILE* hash = tmpfile();
    check(hash != NULL, "temporary hash");
    char* const sum[] = { "/usr/bin/sha256sum", dest, NULL };
    run(sum, hash, stderr);
    rewind(hash);
    char expected[BUSTER_HEX];
    digest(image_digest_file(arm), key, expected);
    char actual[BUSTER_HEX];
    check(fscanf(hash, "%64s", actual) == 1 && !strcmp(actual, expected) && !fclose(hash), "copy digest");
    fprintf(log, "# copy %s %d %llu %s\n", names[arm], copy, (unsigned long long)st.st_ino, actual);
}

static void collect(const char* root, int block, const Group* group)
{
    char dir[] = "/dev/shm/wf7187-units.XXXXXXXX";
    check(mkdtemp(dir) != NULL, "executable copies");
    char path[BUSTER_PATH];
    log_name(path, block, group);
    FILE* log = fopen(path, "wx");
    check(log != NULL, path);
    const int level = level_for(block);
    char list[BUSTER_PATH];
    int n = snprintf(list, sizeof(list), "%s/lists/%s", root, group->list);
    format_path(list, sizeof(list), n);
    char out[BUSTER_PATH];
    n = snprintf(out, sizeof(out), "%s/tmp.o", dir);
    format_path(out, sizeof(out), n);
    char count[16];
    snprintf(count, sizeof(count), "%d", group->count);
    char hash[BUSTER_HEX];
    digest("lists.sha256", group->list, hash);
    fprintf(log, "# block %d O%d pad %d list %s %d %s %s\n", block, level, group->pad, group->list, group->count, hash, dir);
    char exe[BUSTER_ARMS][BUSTER_COPIES][BUSTER_PATH];
    for (int a = 0; a < BUSTER_ARMS; a += 1)
    {
        for (int c = 0; c < BUSTER_COPIES; c += 1)
        {
            copy_program(log, dir, a, c, group->pad, exe[a][c]);
        }
    }

    // A four-program Williams design. Each ordered neighbour pair appears
    // once in a cycle. Copies change between rotations and between cycles.
    // Append the frozen t5s diagnostic to each row without splitting it.
    static const int offsets[] = { 0, 1, 3, 2 };
    for (int r = 0; r < BUSTER_REPEATS; r += 1)
    {
        const int cycle = r / 4;
        const int rot = r % 4;
        const int copy = (cycle + rot) % BUSTER_COPIES;
        for (int pos = 0; pos < BUSTER_ARMS; pos += 1)
        {
            const int a = pos == 4 ? 4 : (rot + offsets[pos]) % 4;
            fprintf(log, "# slot %d %d %d %s %d\n", cycle, rot, pos, names[a], copy);
            char* const command[] = {
                "tools/fault-child", "--bin", exe[a][copy],
                "--list", list, "--expect-list-sha256", hash,
                "--expect-count", count, "--out", out,
                "--prefix", level ? "E2" : "00",
                "--pad-ptrs", level ? "1" : "2", "--pad-bytes", "40",
                "--verify", "--report-rusage", NULL
            };
            FILE* receipt = tmpfile();
            check(receipt != NULL, "temporary receipt");
            run(command, log, receipt);
            rewind(receipt);
            char line[BUSTER_LINE];
            while (fgets(line, sizeof(line), receipt))
            {
                check(fputs(line, log) >= 0, "write receipt");
            }
            check(!ferror(receipt) && !fclose(receipt) && !ferror(log), "read receipt");
        }
    }
    fprintf(log, "# end %d\n", BUSTER_ARMS * BUSTER_REPEATS * group->count);
    check(!fclose(log), path);
    for (int a = 0; a < BUSTER_ARMS; a += 1)
    {
        for (int c = 0; c < BUSTER_COPIES; c += 1)
        {
            check(!unlink(exe[a][c]), "unlink copy");
        }
    }
    check(!rmdir(dir), "unexpected leftover");
    printf("recorded %s at O%d pad %d, %d children\n", group->list, level, group->pad, BUSTER_ARMS * BUSTER_REPEATS * group->count);
}

int main(int argc, char** argv)
{
    check(argc == 2, "usage: capture BLOCK");
    const int block = block_id(argv[1]);
    const char* held = getenv("BUSTER_9700X_HELD");
    check(held && *held, "requires exclusive.sh");
    cpu_set_t cpus;
    check(!sched_getaffinity(0, sizeof(cpus), &cpus) && CPU_COUNT(&cpus) == 1 && CPU_ISSET(2, &cpus), "CPU 2");
    char root[BUSTER_PATH];
    check(getcwd(root, sizeof(root)) && strlen(root) == 53, "need a 53-byte stage path");
    Group batch[3];
    int count = groups(block, batch);
    for (int i = 0; i < count; i += 1)
    {
        collect(root, block, &batch[i]);
    }
    return 0;
}
