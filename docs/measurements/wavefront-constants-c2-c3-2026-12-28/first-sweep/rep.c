#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
extern char** environ;
int main(int c, char** v)
{
    int rounds = atoi(v[1]);
    for (int r = 0; r < rounds; r++)
        for (int i = 3; i < c; i++)
        {
            char* a[] = { v[2], "-c", "-w", v[i], "-o", "/dev/shm/c2cnt.o", 0 };
            pid_t p;
            posix_spawn(&p, v[2], 0, 0, a, environ);
            waitpid(p, 0, 0);
        }
    return 0;
}
