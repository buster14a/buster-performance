// par JOBS FILE: runs FILE's commands, one a line with words separated by one space, up to JOBS at once. A line "---" waits
// for everything before it. The exit status is 1 when a command fails.
#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int running, failed;

static void reap(int until)
{
    while (running > until)
    {
        int ws;
        if (wait(&ws) > 0)
        {
            running -= 1;
            failed |= !WIFEXITED(ws) || WEXITSTATUS(ws) != 0;
        }
        else if (errno != EINTR)
        {
            break;
        }
    }
}

int main(int argc, char** argv)
{
    static char* words[4096];
    if (argc != 3)
    {
        return 2;
    }
    int jobs = atoi(argv[1]);
    FILE* f = fopen(argv[2], "re");
    if (!f)
    {
        perror(argv[2]);
        return 2;
    }
    char* line = NULL;
    size_t cap = 0;
    while (getline(&line, &cap, f) > 0)
    {
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, "---") == 0)
        {
            reap(0);
            continue;
        }
        int w = 0;
        char* p = strdup(line);
        for (char* t; (t = strsep(&p, " "));)
        {
            if (*t)
            {
                words[w++] = t;
            }
        }
        words[w] = NULL;
        if (!w)
        {
            continue;
        }
        reap(jobs - 1);
        pid_t pid = vfork();
        if (pid == 0)
        {
            execv(words[0], words);
            _exit(127);
        }
        running += 1;
    }
    reap(0);
    return failed;
}
