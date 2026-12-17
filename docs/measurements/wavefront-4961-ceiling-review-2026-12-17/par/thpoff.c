// thpoff.c: run a command with transparent huge pages off for it (PR_SET_THP_DISABLE survives exec).
#include <stdio.h>
#include <sys/prctl.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    int result = 1;
    if (argc >= 2 && prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) == 0)
    {
        execv(argv[1], argv + 1);
        perror("execv");
    }
    return result;
}
