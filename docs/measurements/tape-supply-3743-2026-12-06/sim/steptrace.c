// steptrace: runs a command one instruction at a time (PTRACE_SINGLESTEP) and writes every instruction's address,
// eight bytes each, to file descriptor 3. A study tool: the compile's exact instruction stream, for cache models.
#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/types.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>

#include <stddef.h>

int main(int argc, char** argv)
{
    int result = 1;
    if (argc >= 2)
    {
        pid_t child = fork();
        if (child == 0)
        {
            ptrace(PTRACE_TRACEME, 0, 0, 0);
            raise(SIGSTOP);
            close(3);
            execv(argv[1], argv + 1);
            _exit(127);
        }
        else if (child > 0)
        {
            int status = 0;
            waitpid(child, &status, 0);
            ptrace(PTRACE_SETOPTIONS, child, 0, PTRACE_O_EXITKILL);
            static uint64_t buffer[1 << 16];
            size_t count = 0;
            uint64_t total = 0;
            int running = 1;
            int deliver = 0;
            // The first stop is the SIGSTOP before the exec; step from there (the exec's own stop is a SIGTRAP).
            while (running)
            {
                if (ptrace(PTRACE_SINGLESTEP, child, 0, deliver) != 0)
                {
                    running = 0;
                }
                else if (waitpid(child, &status, 0) < 0)
                {
                    running = 0;
                }
                else if (WIFEXITED(status) || WIFSIGNALED(status))
                {
                    result = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
                    running = 0;
                }
                else
                {
                    int sig = WSTOPSIG(status);
                    deliver = (sig == SIGTRAP) ? 0 : sig;
                    errno = 0;
                    long rip = ptrace(PTRACE_PEEKUSER, child, offsetof(struct user_regs_struct, rip), 0);
                    buffer[count] = (uint64_t)rip;
                    count += 1;
                    total += 1;
                    if (count == sizeof(buffer) / sizeof(buffer[0]))
                    {
                        if (write(3, buffer, sizeof(buffer)) != (ssize_t)sizeof(buffer)) { running = 0; }
                        count = 0;
                    }
                }
            }
            if (count != 0)
            {
                if (write(3, buffer, count * 8) < 0) { result = 1; }
            }
            fprintf(stderr, "steptrace: %llu instructions, status %d\n", (unsigned long long)total, result);
        }
    }
    return result;
}
