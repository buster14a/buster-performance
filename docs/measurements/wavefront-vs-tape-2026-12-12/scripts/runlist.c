#define _GNU_SOURCE
#include <errno.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

int main(int argc, char **argv)
{
    const char *dir = NULL;
    const char *list_path = NULL;
    int i = 1;
    while (i < argc)
    {
        if (strcmp(argv[i], "-C") == 0 && i + 1 < argc)
        {
            dir = argv[i + 1];
            i += 2;
        }
        else
        {
            list_path = argv[i++];
        }
    }
    if (!list_path)
    {
        fprintf(stderr, "usage: runlist [-C dir] commands.list\n");
        return 2;
    }
    if (dir && chdir(dir) != 0)
    {
        perror("chdir");
        return 2;
    }
    FILE *f = fopen(list_path, "r");
    if (!f)
    {
        perror("fopen");
        return 2;
    }
    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    int count = 0;
    while ((n = getline(&line, &cap, f)) > 0)
    {
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
        {
            line[--n] = '\0';
        }
        if (n == 0)
        {
            continue;
        }
        char *args[256];
        int na = 0;
        char *p = line;
        while (*p && na < 255)
        {
            while (*p == ' ' || *p == '\t')
            {
                p++;
            }
            if (!*p)
            {
                break;
            }
            if (*p == '\'' || *p == '"')
            {
                char q = *p++;
                args[na++] = p;
                while (*p && *p != q)
                {
                    p++;
                }
                if (*p)
                {
                    *p++ = '\0';
                }
            }
            else
            {
                args[na++] = p;
                while (*p && *p != ' ' && *p != '\t')
                {
                    p++;
                }
                if (*p)
                {
                    *p++ = '\0';
                }
            }
        }
        if (na == 0)
        {
            continue;
        }
        args[na] = NULL;
        pid_t pid;
        int rc = posix_spawnp(&pid, args[0], NULL, NULL, args, environ);
        if (rc != 0)
        {
            fprintf(stderr, "runlist: spawn failed for %s: %s\n", args[0], strerror(rc));
            return 1;
        }
        int status = 0;
        while (waitpid(pid, &status, 0) < 0)
        {
            if (errno != EINTR)
            {
                perror("waitpid");
                return 1;
            }
        }
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        {
            fprintf(stderr, "runlist: command %d failed (status %d): %s\n", count, status, args[0]);
            return 1;
        }
        count++;
    }
    free(line);
    fclose(f);
    return 0;
}
