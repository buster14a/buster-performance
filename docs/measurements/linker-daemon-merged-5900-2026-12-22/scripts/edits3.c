// edits3: times relinks through buster-ld daemons after equal-size edits of one object, every arm in every round, in a new
// order each time (buster#5900).
//
// usage: edits3 ARMS ROUNDS SEED > RAW
//
// ARMS has a line an arm, its fields between tabs: NAME SOCKET OBJECT VARIANT_A VARIANT_B LINKER ARGUMENT... In a round an
// arm writes the other variant's bytes into its OBJECT in place, waits 2 ms, and times LINKER ARGUMENT... with
// BUSTER_LD_SOCKET=SOCKET, from just before posix_spawn to waitpid's return. The first two rounds, the link and the first
// edit, aren't printed. RAW is NAME, round and milliseconds.
#define _GNU_SOURCE
#include <fcntl.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

typedef struct Arm Arm;
struct Arm
{
    char* name;
    char* object;
    char* bytes[2];
    size_t sizes[2];
    char** arguments;
    char** environment;
};

static char* load(const char* path, size_t* size)
{
    FILE* file = fopen(path, "rb");
    char* bytes = malloc(1 << 26);
    *size = file != NULL ? fread(bytes, 1, 1 << 26, file) : 0;
    if (file == NULL || *size == 0)
    {
        perror(path);
        exit(2);
    }
    fclose(file);
    return realloc(bytes, *size);
}

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

int main(int argc, char** argv)
{
    static Arm arms[64];
    int count = 0;
    char* line = NULL;
    size_t room = 0;
    FILE* list = argc == 4 ? fopen(argv[1], "r") : NULL;
    if (list == NULL)
    {
        fprintf(stderr, "usage: edits3 ARMS ROUNDS SEED\n");
        return 2;
    }
    int variables = 0;
    while (environ[variables] != NULL)
    {
        variables += 1;
    }
    while (count < 64 && getline(&line, &room, list) > 0)
    {
        char* fields[1024];
        int n = 0;
        line[strcspn(line, "\n")] = 0;
        for (char* rest = strdup(line); n < 1023 && (fields[n] = strsep(&rest, "\t")) != NULL; n += 1)
        {
        }
        fields[n] = NULL;
        Arm* arm = &arms[count++];
        arm->name = fields[0];
        arm->object = fields[2];
        arm->bytes[0] = load(fields[3], &arm->sizes[0]);
        arm->bytes[1] = load(fields[4], &arm->sizes[1]);
        arm->arguments = malloc((size_t)(n - 4) * sizeof(char*));
        memcpy(arm->arguments, fields + 5, (size_t)(n - 4) * sizeof(char*));
        arm->environment = malloc((size_t)(variables + 2) * sizeof(char*));
        memcpy(arm->environment, environ, (size_t)variables * sizeof(char*));
        asprintf(&arm->environment[variables], "BUSTER_LD_SOCKET=%s", fields[1]);
        arm->environment[variables + 1] = NULL;
    }
    const int rounds = atoi(argv[2]);
    uint64_t state = strtoull(argv[3], NULL, 10) * 2 + 1;
    for (int round = -2; round < rounds; round += 1)
    {
        int order[64];
        for (int i = 0; i < count; i += 1)
        {
            state = state * 6364136223846793005ull + 1442695040888963407ull;
            const int j = (int)((state >> 33) % (uint64_t)(i + 1));
            order[i] = order[j];
            order[j] = i;
        }
        for (int i = 0; i < count; i += 1)
        {
            const Arm* arm = &arms[order[i]];
            const int v = round & 1;
            const int file = open(arm->object, O_WRONLY | O_CREAT, 0644);
            if (file < 0 || ftruncate(file, (off_t)arm->sizes[v]) != 0 || pwrite(file, arm->bytes[v], arm->sizes[v], 0) != (ssize_t)arm->sizes[v])
            {
                perror(arm->object);
                return 2;
            }
            close(file);
            usleep(2000);
            pid_t pid = 0;
            int status = -1;
            const double begin = now();
            if (posix_spawn(&pid, arm->arguments[0], NULL, NULL, arm->arguments, arm->environment) == 0)
            {
                waitpid(pid, &status, 0);
            }
            const double end = now();
            if (status != 0)
            {
                fprintf(stderr, "edits3: %s, round %d failed (%d)\n", arm->name, round, status);
                return 1;
            }
            if (round >= 0)
            {
                printf("%s\t%d\t%.4f\n", arm->name, round, end - begin);
            }
        }
    }
    return 0;
}
