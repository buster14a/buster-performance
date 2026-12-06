// nothp: runs a command with transparent huge pages disabled for it and its children (PR_SET_THP_DISABLE is
// inherited across fork and kept across execve).
#include <stdio.h>
#include <sys/prctl.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    int status = 2;
    if (argc >= 2 && prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) == 0)
    {
        execv(argv[1], argv + 1);
        perror("nothp: execv");
        status = 127;
    }
    else
    {
        fprintf(stderr, "usage: nothp PROGRAM ARGUMENT...\n");
    }
    return status;
}
