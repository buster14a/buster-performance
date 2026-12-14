// Exec a file while this process holds it open for writing, then while it holds only a MAP_SHARED writable
// mapping of it (descriptor closed): ETXTBSY or not.
#define _GNU_SOURCE
#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
static void attempt(const char* what, char* file)
{
    pid_t child = 0;
    char* arguments[] = { file, 0 };
    const int error = posix_spawn(&child, file, 0, 0, arguments, environ);
    int status = 0;
    if (error == 0)
    {
        waitpid(child, &status, 0);
    }
    printf("%s: %s, status 0x%x\n", what, error ? strerrorname_np(error) : "spawned", status);
}
int main(int argc, char** argv)
{
    (void)argc;
    const int fd = open(argv[1], O_RDWR | O_CLOEXEC);
    attempt("open O_RDWR", argv[1]);
    struct stat st;
    fstat(fd, &st);
    void* mapped = mmap(0, (size_t)st.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    attempt("descriptor closed, MAP_SHARED writable mapping kept", argv[1]);
    munmap(mapped, (size_t)st.st_size);
    attempt("mapping unmapped", argv[1]);
    return 0;
}
