// thpoff COMMAND...: runs COMMAND with transparent huge pages disabled for it (inherited across exec).
#include <stdio.h>
#include <sys/prctl.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    int result = 1;
    if (argc >= 2 && prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) == 0)
    {
        execvp(argv[1], argv + 1);
        perror("execvp");
    }
    return result;
}
