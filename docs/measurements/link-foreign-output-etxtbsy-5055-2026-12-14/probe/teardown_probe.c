// Is a child's address-space teardown inside its parent's waitpid? argv: THREADS MEGABYTES ROUNDS. The child touches
// MEGABYTES of anonymous memory, starts THREADS parked threads and signals the parent through a pipe, then exits; the
// parent times from the pipe's byte to waitpid's return. A teardown in the wait takes time with the memory's size.
#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static void* park(void* argument)
{
    (void)argument;
    while (1)
    {
        pause();
    }
    return 0;
}

static uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

int main(int argc, char** argv)
{
    const int threads = argc > 1 ? atoi(argv[1]) : 0;
    const uint64_t bytes = (argc > 2 ? strtoull(argv[2], 0, 10) : 256) << 20;
    const int rounds = argc > 3 ? atoi(argv[3]) : 5;
    uint64_t total = 0;
    for (int round = 0; round < rounds; round += 1)
    {
        int pipe_fds[2];
        pipe(pipe_fds);
        const pid_t child = fork();
        if (child == 0)
        {
            uint8_t* memory = mmap(0, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            for (uint64_t i = 0; i < bytes; i += 4096)
            {
                memory[i] = 1;
            }
            for (int t = 0; t < threads; t += 1)
            {
                pthread_t thread;
                pthread_create(&thread, 0, park, 0);
            }
            char byte = 1;
            write(pipe_fds[1], &byte, 1);
            exit(0);
        }
        close(pipe_fds[1]);
        char byte = 0;
        read(pipe_fds[0], &byte, 1);
        const uint64_t begin = now_ns();
        int status = 0;
        waitpid(child, &status, 0);
        total += now_ns() - begin;
        close(pipe_fds[0]);
    }
    printf("threads %2d, %llu MB: waitpid after the child's last write %.3f ms on average\n", threads, (unsigned long long)(bytes >> 20),
           (double)total / 1e6 / rounds);
    return 0;
}
