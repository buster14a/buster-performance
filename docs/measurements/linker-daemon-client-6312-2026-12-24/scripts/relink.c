// relink: times unchanged relinks through buster-ld daemons, every arm once a round in a new order (buster#6107).
//
// usage: relink ARMS ROUNDS SEED > RAW
//
// ARMS has a line an arm, its fields between tabs: NAME SOCKET LINKER ARGUMENT... Each round times, for each arm, the client
// ("client": LINKER ARGUMENT... with BUSTER_LD_SOCKET=SOCKET, from just before posix_spawn to waitpid's return) and a request
// that this process sends to the daemon itself ("daemon": from connect to the response's last byte). Twenty rounds go first,
// untimed. An arm whose NAME starts with "head" takes the request that #6312 changed, with LD_RUN_PATH, LD_LIBRARY_PATH (both
// unset here), the umask and the directory's identity. A relink must leave the output's time of modification as it was, or the run fails: it wasn't a kept one. RAW is
// NAME, mode, round and microseconds.
#define _GNU_SOURCE
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

typedef struct Arm Arm;
struct Arm
{
    char* name;
    char* socket;
    char** arguments;
    char** environment;
    char* output;
    char* wire;
    size_t wire_length;
    uint32_t magic;
    struct timespec made;
};

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3;
}

static void append(Arm* arm, const void* bytes, size_t length)
{
    arm->wire = realloc(arm->wire, arm->wire_length + length);
    memcpy(arm->wire + arm->wire_length, bytes, length);
    arm->wire_length += length;
}

static void append_text(Arm* arm, const char* text)
{
    const uint32_t length = (uint32_t)strlen(text);
    append(arm, &length, 4);
    append(arm, text, length + 1);
}

// The client's request (buster_ld_client_request).
static void request_make(Arm* arm)
{
    char* cwd = getcwd(NULL, 0);
    const int head = strncmp(arm->name, "head", 4) == 0;
    const size_t header_length = head ? 40 : 16;
    uint32_t header[10] = { head ? 0x37444C42u : 0x36444C42u, 0, 0, 0, 022 };
    struct stat here;
    stat(".", &here);
    memcpy(header + 6, &(uint64_t){ here.st_dev }, 8);
    memcpy(header + 8, &(uint64_t){ here.st_ino }, 8);
    append(arm, header, header_length);
    append_text(arm, cwd);
    if (head)
    {
        append_text(arm, "");
        append_text(arm, "");
    }
    for (char** a = arm->arguments + 1; *a != NULL; a += 1)
    {
        append_text(arm, *a);
        header[2] += 1;
    }
    header[3] = (uint32_t)(arm->wire_length - header_length);
    memcpy(arm->wire, header, header_length);
    arm->magic = header[0];
    free(cwd);
}

static int request_send(const Arm* arm)
{
    struct sockaddr_un address = { .sun_family = AF_UNIX };
    snprintf(address.sun_path, sizeof(address.sun_path), "%s", arm->socket);
    const int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    int result = 1;
    if (connect(fd, (struct sockaddr*)&address, sizeof(address)) == 0)
    {
        size_t sent = 0;
        while (sent < arm->wire_length)
        {
            const ssize_t n = send(fd, arm->wire + sent, arm->wire_length - sent, MSG_NOSIGNAL);
            if (n <= 0)
            {
                break;
            }
            sent += (size_t)n;
        }
        uint32_t response[3] = { 0 };
        const ssize_t got = recv(fd, response, sizeof(response), MSG_WAITALL);
        result = got == sizeof(response) && response[0] == arm->magic && response[2] == 0 ? (int)response[1] : 1;
    }
    close(fd);
    return result;
}

static int client_run(const Arm* arm)
{
    pid_t pid = 0;
    int status = -1;
    if (posix_spawn(&pid, arm->arguments[0], NULL, NULL, arm->arguments, arm->environment) == 0)
    {
        waitpid(pid, &status, 0);
    }
    return status;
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
        fprintf(stderr, "usage: relink ARMS ROUNDS SEED\n");
        return 2;
    }
    int variables = 0;
    while (environ[variables] != NULL)
    {
        variables += 1;
    }
    while (count < 64 && getline(&line, &room, list) > 0)
    {
        char** fields = malloc(4096 * sizeof(char*));
        int n = 0;
        line[strcspn(line, "\n")] = 0;
        for (char* rest = strdup(line); n < 4095 && (fields[n] = strsep(&rest, "\t")) != NULL; n += 1)
        {
        }
        fields[n] = NULL;
        Arm* arm = &arms[count++];
        arm->name = fields[0];
        arm->socket = fields[1];
        arm->arguments = fields + 2;
        arm->output = fields[n - 1];
        arm->environment = malloc((size_t)(variables + 2) * sizeof(char*));
        memcpy(arm->environment, environ, (size_t)variables * sizeof(char*));
        asprintf(&arm->environment[variables], "BUSTER_LD_SOCKET=%s", arm->socket);
        arm->environment[variables + 1] = NULL;
        request_make(arm);
        struct stat st;
        if (client_run(arm) != 0 || client_run(arm) != 0 || stat(arm->output, &st) != 0)
        {
            fprintf(stderr, "relink: %s doesn't link\n", arm->name);
            return 1;
        }
        arm->made = st.st_mtim;
    }
    const int rounds = atoi(argv[2]);
    uint64_t state = strtoull(argv[3], NULL, 10) * 2 + 1;
    for (int round = -20; round < rounds; round += 1)
    {
        int order[128];
        for (int i = 0; i < 2 * count; i += 1)
        {
            state = state * 6364136223846793005ull + 1442695040888963407ull;
            const int j = (int)((state >> 33) % (uint64_t)(i + 1));
            order[i] = order[j];
            order[j] = i;
        }
        for (int i = 0; i < 2 * count; i += 1)
        {
            const Arm* arm = &arms[order[i] / 2];
            const int direct = order[i] & 1;
            const double begin = now();
            const int status = direct ? request_send(arm) : client_run(arm);
            const double end = now();
            if (status != 0)
            {
                fprintf(stderr, "relink: %s, round %d failed (%d)\n", arm->name, round, status);
                return 1;
            }
            if (round >= 0)
            {
                printf("%s\t%s\t%d\t%.2f\n", arm->name, direct ? "daemon" : "client", round, end - begin);
            }
        }
    }
    for (int i = 0; i < count; i += 1)
    {
        struct stat st;
        if (stat(arms[i].output, &st) != 0 || st.st_mtim.tv_sec != arms[i].made.tv_sec || st.st_mtim.tv_nsec != arms[i].made.tv_nsec)
        {
            fprintf(stderr, "relink: %s's output was written again\n", arms[i].name);
            return 1;
        }
    }
    return 0;
}
