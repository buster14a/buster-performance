// Runs a program with transparent huge pages off for it (PR_SET_THP_DISABLE), so every page it touches is 4 KiB
// and its smaps shows what it touched (buster#5673).
// build: clang -O2 -Wall -Wextra -Werror thpoff.c -o thpoff
#include <stdio.h>
#include <sys/prctl.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    int result = 2;
    if (argc >= 2 && prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) == 0)
    {
        execv(argv[1], argv + 1);
        perror(argv[1]);
        result = 1;
    }
    return result;
}
