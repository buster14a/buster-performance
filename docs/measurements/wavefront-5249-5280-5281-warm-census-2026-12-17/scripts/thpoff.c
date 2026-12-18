#define _GNU_SOURCE
#include <stdio.h>
#include <sys/prctl.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc < 2)
    {
        fprintf(stderr, "usage: thpoff CMD [ARGS...]\n");
    }
    else if (prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) != 0)
    {
        perror("prctl(PR_SET_THP_DISABLE)");
        rc = 124;
    }
    else
    {
        execvp(argv[1], argv + 1);
        perror("execvp");
        rc = 127;
    }
    return rc;
}
