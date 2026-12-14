// Does a child's MAP_SHARED writable mapping of a file outlive the parent's waitpid, so that an exec of the file
// right after the wait fails with ETXTBSY? argv: FILE (an executable that exits 42), THREADS, ROUNDS, UNMAP (0/1).
// The child maps FILE (O_RDWR, MAP_SHARED, PROT_READ|PROT_WRITE), closes the descriptor, touches a page, starts
// THREADS threads that park, and exits with exit_group; the parent waits for it and spawns FILE at once.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

static void* park(void* argument)
{
    (void)argument;
    while (1)
    {
        pause();
    }
    return 0;
}

int main(int argc, char** argv)
{
    const char* file = argc > 1 ? argv[1] : 0;
    const int threads = argc > 2 ? atoi(argv[2]) : 0;
    const int rounds = argc > 3 ? atoi(argv[3]) : 1000;
    const int unmap = argc > 4 ? atoi(argv[4]) : 0;
    const uint64_t extra = argc > 5 ? strtoull(argv[5], 0, 10) : 0;
    int counts[8] = { 0 };
    // 0 ran 42, 1 ETXTBSY, 2 other spawn error, 3 other status
    int other_errno = 0;
    int other_status = 0;
    for (int round = 0; file != 0 && round < rounds; round += 1)
    {
        const pid_t child = fork();
        if (child == 0)
        {
            const int fd = open(file, O_RDWR | O_CLOEXEC);
            struct stat st;
            fstat(fd, &st);
            uint8_t* mapped = mmap(0, (size_t)st.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
            close(fd);
            if (mapped == MAP_FAILED)
            {
                _exit(3);
            }
            // Rewrite a byte with its own value, dirtying the page as the writer does.
            mapped[st.st_size - 1] = mapped[st.st_size - 1];
            if (extra != 0)
            {
                // An anonymous region the address space's teardown has to free.
                uint8_t* anonymous = mmap(0, extra, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
                for (uint64_t i = 0; anonymous != MAP_FAILED && i < extra; i += 4096)
                {
                    anonymous[i] = 1;
                }
            }
            for (int t = 0; t < threads; t += 1)
            {
                pthread_t thread;
                pthread_create(&thread, 0, park, 0);
            }
            if (unmap)
            {
                munmap(mapped, (size_t)st.st_size);
            }
            exit(0);
        }
        int status = 0;
        waitpid(child, &status, 0);
        pid_t run = 0;
        char* arguments[] = { (char*)file, 0 };
        const int error = posix_spawn(&run, file, 0, 0, arguments, environ);
        if (error == 0)
        {
            int run_status = 0;
            waitpid(run, &run_status, 0);
            if (WIFEXITED(run_status) && WEXITSTATUS(run_status) == 42)
            {
                counts[0] += 1;
            }
            else
            {
                counts[3] += 1;
                other_status = run_status;
            }
        }
        else if (error == ETXTBSY)
        {
            counts[1] += 1;
        }
        else
        {
            counts[2] += 1;
            other_errno = error;
        }
    }
    printf("threads %d unmap %d extra %llu: ran %d, ETXTBSY %d, other spawn error %d (%s), other status %d (0x%x)\n", threads, unmap,
           (unsigned long long)extra, counts[0], counts[1], counts[2], other_errno ? strerror(other_errno) : "-", counts[3], other_status);
    return 0;
}
