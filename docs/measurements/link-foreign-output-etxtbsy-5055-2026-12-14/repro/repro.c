// Way 5's link and run in a loop: spawn COMPILER link-foreign [EXTRA...] -o OUTPUT OBJECT, wait for it, and at once
// spawn OUTPUT, as foreign_driver_test_threads and object_test_run_environment do. Records every outcome by its spawn
// error or wait status. On a failed spawn it retries the exec every 50 us and reports how long the error lasted.
// argv: COMPILER OBJECT OUTPUT ROUNDS FRESH(0: keep the output between rounds, 1: unlink it first) [EXTRA...]
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>

extern char** environ;

// A reader of the link's /proc/PID/stat for its whole life, as ps or a monitoring agent reads it now and then: each
// read takes a reference to the process's address space (get_task_mm) for its length.
static volatile pid_t watched;
static volatile int watching;
static void* watch(void* argument)
{
    (void)argument;
    while (watching)
    {
        const pid_t pid = watched;
        if (pid > 0)
        {
            char path[64];
            char text[1024];
            snprintf(path, sizeof(path), "/proc/%d/stat", (int)pid);
            const int fd = open(path, O_RDONLY | O_CLOEXEC);
            while (fd >= 0 && watched == pid && pread(fd, text, sizeof(text), 0) > 0)
            {
            }
            if (fd >= 0)
            {
                close(fd);
            }
        }
    }
    return 0;
}

static uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

// Spawns `arguments` with stdout and stderr to /dev/null; returns the spawn error, and the wait status in *status.
static int run(char* const* arguments, int* status)
{
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", O_WRONLY, 0);
    pid_t child = 0;
    const int error = posix_spawn(&child, arguments[0], &actions, 0, arguments, environ);
    *status = -1;
    if (error == 0)
    {
        waitpid(child, status, 0);
    }
    posix_spawn_file_actions_destroy(&actions);
    return error;
}

static int run_watched(char* const* arguments, int* status)
{
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", O_WRONLY, 0);
    pid_t child = 0;
    const int error = posix_spawn(&child, arguments[0], &actions, 0, arguments, environ);
    *status = -1;
    if (error == 0)
    {
        watched = child;
        waitpid(child, status, 0);
        watched = 0;
    }
    posix_spawn_file_actions_destroy(&actions);
    return error;
}

int main(int argc, char** argv)
{
    if (argc < 6)
    {
        fprintf(stderr, "usage: repro COMPILER OBJECT OUTPUT ROUNDS FRESH [EXTRA...]\n");
        return 2;
    }
    char* compiler = argv[1];
    char* object = argv[2];
    char* output = argv[3];
    const int rounds = atoi(argv[4]);
    const int fresh = atoi(argv[5]);
    const char* watch_setting = getenv("REPRO_WATCH");
    const int readers = watch_setting != 0 ? atoi(watch_setting) : 0;
    watching = readers > 0;
    for (int r = 0; r < readers; r += 1)
    {
        pthread_t reader;
        pthread_create(&reader, 0, watch, 0);
    }
    char* link[32];
    int count = 0;
    link[count++] = compiler;
    link[count++] = (char*)"link-foreign";
    for (int i = 6; i < argc && count < 28; i += 1)
    {
        link[count++] = argv[i];
    }
    link[count++] = (char*)"-o";
    link[count++] = output;
    link[count++] = object;
    link[count] = 0;
    char* program[] = { output, 0 };
    int ran = 0;
    int link_failed = 0;
    int by_errno[256] = { 0 };
    int wrong_status = 0;
    uint64_t longest_ns = 0;
    uint64_t total_ns = 0;
    for (int round = 0; round < rounds; round += 1)
    {
        if (fresh)
        {
            unlink(output);
        }
        int status = 0;
        const int link_error = readers > 0 ? run_watched(link, &status) : run(link, &status);
        if (link_error != 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
        {
            link_failed += 1;
            continue;
        }
        const int error = run(program, &status);
        if (error == 0 && WIFEXITED(status) && WEXITSTATUS(status) == 42)
        {
            ran += 1;
        }
        else if (error == 0)
        {
            wrong_status += 1;
            fprintf(stderr, "round %d: status 0x%x\n", round, status);
        }
        else
        {
            by_errno[error < 256 ? error : 0] += 1;
            // How long the error lasts: retry every 50 us until the program runs, for up to 2 s.
            const uint64_t begin = now_ns();
            int again = error;
            while (again != 0 && now_ns() - begin < 2000000000ull)
            {
                const struct timespec pause = { .tv_sec = 0, .tv_nsec = 50000 };
                nanosleep(&pause, 0);
                again = run(program, &status);
            }
            const uint64_t lasted = now_ns() - begin;
            total_ns += lasted;
            longest_ns = lasted > longest_ns ? lasted : longest_ns;
            fprintf(stderr, "round %d: spawn error %s; ran after %.3f ms with status 0x%x\n", round, strerrorname_np(error), (double)lasted / 1e6,
                    status);
        }
    }
    printf("%d rounds: %d ran 42, %d link failures, %d wrong statuses", rounds, ran, link_failed, wrong_status);
    for (int e = 0; e < 256; e += 1)
    {
        if (by_errno[e] != 0)
        {
            printf(", %d %s", by_errno[e], strerrorname_np(e));
        }
    }
    printf("; longest %.3f ms, mean %.3f ms\n", (double)longest_ns / 1e6,
           (double)total_ns / 1e6 / (double)(rounds - ran - link_failed - wrong_status > 0 ? rounds - ran - link_failed - wrong_status : 1));
    return 0;
}
