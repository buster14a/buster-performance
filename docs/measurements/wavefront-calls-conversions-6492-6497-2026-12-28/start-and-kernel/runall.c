// runall BIN LIST OUT [OPTIONS]: runs BIN once for each line of LIST (tab-separated arguments), one after another
#define _GNU_SOURCE
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
extern char** environ;
int main(int argc, char** argv)
{
    static char line[1 << 16]; FILE* f = fopen(argv[2], "r"); int bad = 0, n = 0;
    while (f && fgets(line, sizeof line, f))
    {
        char* a[256]; int k = 0; a[k++] = argv[1];
        for (int i = 4; i < argc; i += 1) a[k++] = argv[i];
        line[strcspn(line, "\n")] = 0;
        for (char* t = strtok(line, "\t"); t && k < 250; t = strtok(NULL, "\t")) a[k++] = t;
        a[k++] = "-o"; a[k++] = argv[3]; a[k] = NULL;
        pid_t p; int s = 0;
        if (posix_spawn(&p, argv[1], NULL, NULL, a, environ) != 0) return 2;
        waitpid(p, &s, 0); bad += s != 0; n += 1;
    }
    if (bad) fprintf(stderr, "%d of %d failed\n", bad, n);
    return bad != 0;
}
