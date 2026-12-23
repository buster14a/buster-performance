// Runs a command without transparent huge pages.
#include <sys/prctl.h>
#include <unistd.h>
int main(int argc, char** argv)
{
    (void)argc;
    return prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) == 0 && execvp(argv[1], argv + 1) != 0 ? 1 : 2;
}
