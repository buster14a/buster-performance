// nothp PROGRAM ARGS...: the program with transparent huge pages off for its process (PR_SET_THP_DISABLE is kept
// across execve): what its faults cost when the kernel has no huge page to give and nobody waits for one.
#include <stdio.h>
#include <sys/prctl.h>
#include <unistd.h>
int main(int argc, char** argv)
{
    int status = 2;
    if (argc >= 2 && prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) == 0)
    {
        execv(argv[1], argv + 1);
        perror("execv");
    }
    return status;
}
