// thp on|off CMD...: runs CMD with or without transparent huge pages
#include <stdio.h>
#include <string.h>
#include <sys/prctl.h>
#include <unistd.h>
int main(int argc, char** argv)
{
    if (argc < 3 || prctl(PR_SET_THP_DISABLE, strcmp(argv[1], "off") == 0, 0, 0, 0) != 0) return 2;
    execvp(argv[2], argv + 2); perror(argv[2]); return 127;
}
