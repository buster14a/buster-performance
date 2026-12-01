// launch.c: runs TOGGLE with the environment variable NAME set, as a reference for measure-compile.
#include <stdlib.h>
#include <unistd.h>
int main(int argc, char** argv)
{
    (void)argc;
    setenv(NAME, "1", 1);
    argv[0] = TOGGLE;
    execv(TOGGLE, argv);
    return 127;
}
