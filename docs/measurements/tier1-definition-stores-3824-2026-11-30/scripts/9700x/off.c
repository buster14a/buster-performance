// off.c: runs compiler-toggle2 with the rule off (BUSTER_DEFINITION_STORES_OFF), as a reference for measure-compile.
#include <stdlib.h>
#include <unistd.h>
int main(int argc, char** argv)
{
    (void)argc;
    setenv("BUSTER_DEFINITION_STORES_OFF", "1", 1);
    argv[0] = TOGGLE;
    execv(TOGGLE, argv);
    return 127;
}
