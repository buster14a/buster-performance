// young: rewrites of equal size within the clock's tick in which a link through buster-ld's daemon read or wrote the file
// (buster#6107), by requests on the socket itself, so that two links fit in one tick.
//
// usage: young LD ROUNDS    in a directory with m.o, v1.o and v2.o, on a file system whose times are the clock's ticks
//
//   patch:  v.o rewritten after each link of one line
//   cache:  v.o rewritten between two lines' full links (their outputs are removed first)
//   output: two lines that write one output in turn
// Prints how many outputs weren't a fresh link's.
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

static char* load(const char* path, size_t* size)
{
    static char pool[8][1 << 20];
    static int next;
    char* bytes = pool[next++ & 7];
    const int fd = open(path, O_RDONLY);
    const ssize_t n = fd >= 0 ? read(fd, bytes, 1 << 20) : -1;
    *size = n > 0 ? (size_t)n : 0;
    close(fd);
    return bytes;
}

static void store(const char* path, const char* bytes, size_t size)
{
    const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (write(fd, bytes, size) != (ssize_t)size)
    {
        perror(path);
        exit(2);
    }
    close(fd);
}

static int request(const char* object, const char* output)
{
    static char wire[65536];
    size_t at = 16;
    char cwd[4096];
    const char* words[] = { getcwd(cwd, sizeof(cwd)), "m.o", object, "-o", output };
    for (int i = 0; i < 5; i += 1)
    {
        const uint32_t length = (uint32_t)strlen(words[i]);
        memcpy(wire + at, &length, 4);
        memcpy(wire + at + 4, words[i], length + 1);
        at += 4 + length + 1;
    }
    const uint32_t header[4] = { 0x36444C42u, 0, 4, (uint32_t)(at - 16) };
    memcpy(wire, header, 16);
    struct sockaddr_un address = { .sun_family = AF_UNIX, .sun_path = "/tmp/young.s" };
    const int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    uint32_t response[3] = { 0, 1, 0 };
    const int sent = connect(fd, (struct sockaddr*)&address, sizeof(address)) == 0 && send(fd, wire, at, 0) == (ssize_t)at;
    const int got = sent && recv(fd, response, 12, MSG_WAITALL) == 12;
    close(fd);
    return got ? (int)response[1] : 1;
}

static int old(const char* output, const char* fresh)
{
    size_t a = 0;
    size_t b = 0;
    const char* x = load(output, &a);
    const char* y = load(fresh, &b);
    return a != b || a == 0 || memcmp(x, y, a) != 0;
}

int main(int argc, char** argv)
{
    const char* fresh[2] = { "f1", "f2" };
    char command[4096];
    const int rounds = argc == 3 ? atoi(argv[2]) : 0;
    static char variants[2][1 << 20];
    size_t size = 0;
    for (int v = 0; v < 2; v += 1)
    {
        snprintf(command, sizeof(command), "%s m.o v%d.o -o f%d", argv[1], v + 1, v + 1);
        const char* bytes = load(v == 0 ? "v1.o" : "v2.o", &size);
        memcpy(variants[v], bytes, size);
        if (system(command) != 0)
        {
            return 2;
        }
    }
    snprintf(command, sizeof(command), "%s --daemon --socket /tmp/young.s 2> daemon.err & sleep 0.3", argv[1]);
    if (system(command) != 0)
    {
        return 2;
    }
    int counts[3] = { 0 };
    int failed = 0;
    for (int i = 0; i < rounds; i += 1)
    {
        const int v = i & 1;
        store("v.o", variants[v], size);
        failed += request("v.o", "p");
        counts[0] += old("p", fresh[v]);
        // Between two lines, each a full link.
        store("v.o", variants[!v], size);
        unlink("a");
        failed += request("v.o", "a");
        store("v.o", variants[v], size);
        unlink("b");
        failed += request("v.o", "b");
        counts[1] += old("b", fresh[v]);
        failed += request(v == 0 ? "v1.o" : "v2.o", "w");
        counts[2] += old("w", fresh[v]);
    }
    printf("patch %d, cache %d, output %d of %d old; %d failed\n", counts[0], counts[1], counts[2], rounds, failed);
    snprintf(command, sizeof(command), "%s --stop --socket /tmp/young.s", argv[1]);
    return system(command);
}
