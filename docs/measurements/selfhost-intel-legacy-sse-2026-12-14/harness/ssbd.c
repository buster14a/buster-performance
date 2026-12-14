#include <stdio.h>
#include <unistd.h>
#include <sys/prctl.h>
#include <linux/prctl.h>
int main(int argc, char **argv)
{
    if (prctl(PR_SET_SPECULATION_CTRL, PR_SPEC_STORE_BYPASS, PR_SPEC_DISABLE, 0, 0) != 0) { perror("prctl"); return 1; }
    execv(argv[1], argv + 1);
    perror("execv");
    return 1;
}
