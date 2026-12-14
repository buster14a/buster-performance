// Runs a command with transparent huge pages off for its address space (an experiment for buster#4991).
#include <stdio.h>
#include <sys/prctl.h>
#include <unistd.h>
int main(int argc, char** argv)
{
    (void)argc;
    if (prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) != 0) perror("prctl");
    execv(argv[1], argv + 1);
    perror("execv");
    return 127;
}
