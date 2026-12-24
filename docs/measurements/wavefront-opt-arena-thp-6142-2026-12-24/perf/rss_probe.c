#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/ptrace.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

static void read_status_kb(pid_t pid, long* vmhwm, long* vmrss, long* rssanon, long* vmsize)
{
    char path[64], line[256];
    snprintf(path, sizeof(path), "/proc/%d/status", (int)pid);
    FILE* fp = fopen(path, "r");
    if (!fp) return;
    while (fgets(line, sizeof(line), fp))
    {
        long v = 0;
        if (sscanf(line, "VmHWM: %ld kB", &v) == 1) *vmhwm = v;
        else if (sscanf(line, "VmRSS: %ld kB", &v) == 1) *vmrss = v;
        else if (sscanf(line, "RssAnon: %ld kB", &v) == 1) *rssanon = v;
        else if (sscanf(line, "VmSize: %ld kB", &v) == 1) *vmsize = v;
    }
    fclose(fp);
}

int main(int argc, char** argv)
{
    int idx = 1;
    int nothp = 0;
    const char* label = "run";
    while (idx < argc)
    {
        if (strcmp(argv[idx], "--nothp") == 0) { nothp = 1; idx++; }
        else if (strcmp(argv[idx], "--label") == 0 && idx + 1 < argc) { label = argv[idx + 1]; idx += 2; }
        else if (strcmp(argv[idx], "--") == 0) { idx++; break; }
        else break;
    }
    if (idx >= argc) return 2;
    pid_t pid = fork();
    if (pid == 0)
    {
        if (nothp) (void)prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0);
        if (ptrace(PTRACE_TRACEME, 0, NULL, NULL) != 0) _exit(125);
        raise(SIGSTOP);
        execvp(argv[idx], argv + idx);
        _exit(127);
    }
    int status = 0;
    struct rusage ru = { 0 };
    if (wait4(pid, &status, 0, &ru) != pid || !WIFSTOPPED(status)) return 3;
    if (ptrace(PTRACE_SETOPTIONS, pid, 0, (void*)PTRACE_O_TRACEEXIT) != 0) return 4;
    ptrace(PTRACE_CONT, pid, 0, 0);
    long vmhwm = -1, vmrss = -1, rssanon = -1, vmsize = -1;
    int exit_code = -1;
    for (;;)
    {
        if (wait4(pid, &status, 0, &ru) != pid)
        {
            if (errno == EINTR) continue;
            return 5;
        }
        if (WIFEXITED(status))
        {
            exit_code = WEXITSTATUS(status);
            break;
        }
        if (WIFSIGNALED(status))
        {
            exit_code = 128 + WTERMSIG(status);
            break;
        }
        if (WIFSTOPPED(status))
        {
            int sig = WSTOPSIG(status);
            if (sig == SIGTRAP && ((status >> 16) == PTRACE_EVENT_EXIT))
            {
                read_status_kb(pid, &vmhwm, &vmrss, &rssanon, &vmsize);
                ptrace(PTRACE_CONT, pid, 0, 0);
            }
            else if (sig == SIGTRAP)
            {
                ptrace(PTRACE_CONT, pid, 0, 0);
            }
            else
            {
                ptrace(PTRACE_CONT, pid, 0, (void*)(long)sig);
            }
        }
    }
    printf("RSS\t%s\trc=%d\tVmHWM_kB=%ld\tVmRSS_kB=%ld\tRssAnon_kB=%ld\tVmSize_kB=%ld\tmaxrss_kB=%ld\tminflt=%ld\n",
           label, exit_code, vmhwm, vmrss, rssanon, vmsize, ru.ru_maxrss, ru.ru_minflt);
    return exit_code;
}
