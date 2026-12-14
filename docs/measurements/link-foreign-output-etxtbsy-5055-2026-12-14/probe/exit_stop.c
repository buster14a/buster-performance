// Runs COMPILER link-foreign -o OUTPUT OBJECT traced, stops it at the start of its exit (PTRACE_EVENT_EXIT), before
// its address space goes, and there spawns OUTPUT: ETXTBSY while the link still holds its output open for writing.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        return 2;
    }
    char* link[] = { argv[1], (char*)"link-foreign", (char*)"-o", argv[2], argv[3], 0 };
    const pid_t child = fork();
    if (child == 0)
    {
        if (ptrace(PTRACE_TRACEME, 0, 0, 0) == 0)
        {
            execv(link[0], link);
        }
        _exit(127);
    }
    int status = 0;
    waitpid(child, &status, 0);
    if (!WIFSTOPPED(status) || ptrace(PTRACE_SETOPTIONS, child, 0, (void*)(long)(PTRACE_O_TRACEEXIT | PTRACE_O_EXITKILL)) != 0)
    {
        printf("no trace: status 0x%x, %s\n", status, strerror(errno));
        return 1;
    }
    ptrace(PTRACE_CONT, child, 0, 0);
    int at_exit = -1;
    int link_status = -1;
    while (waitpid(child, &status, 0) == child)
    {
        if (WIFEXITED(status) || WIFSIGNALED(status))
        {
            link_status = status;
            break;
        }
        int forwarded = WSTOPSIG(status);
        if (status >> 8 == (SIGTRAP | (PTRACE_EVENT_EXIT << 8)))
        {
            pid_t run = 0;
            char* arguments[] = { argv[2], 0 };
            at_exit = posix_spawn(&run, argv[2], 0, 0, arguments, environ);
            int run_status = 0;
            if (at_exit == 0)
            {
                waitpid(run, &run_status, 0);
            }
            printf("at the exit stop: %s, status 0x%x\n", at_exit ? strerrorname_np(at_exit) : "ran", run_status);
            forwarded = 0;
        }
        else if (WSTOPSIG(status) == SIGTRAP)
        {
            forwarded = 0;
        }
        ptrace(PTRACE_CONT, child, 0, (void*)(long)forwarded);
    }
    printf("link status 0x%x\n", link_status);
    return 0;
}
