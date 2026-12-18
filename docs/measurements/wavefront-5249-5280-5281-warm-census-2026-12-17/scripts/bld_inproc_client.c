#define _GNU_SOURCE
#include <errno.h>
#include <limits.h>
#include <sched.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define BUSTER_LD_MAGIC 0x36444C42u

typedef struct BldWireReq
{
    uint32_t magic;
    uint32_t kind;
    uint32_t argc;
    uint32_t payload_bytes;
} BldWireReq;

typedef struct BldWireResp
{
    uint32_t magic;
    int32_t exit_code;
    uint32_t stderr_bytes;
} BldWireResp;

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static bool send_all(int fd, const void* buf, size_t len)
{
    const uint8_t* p = (const uint8_t*)buf;
    size_t off = 0;
    while (off < len)
    {
        ssize_t n = send(fd, p + off, len - off, MSG_NOSIGNAL);
        if (n > 0) off += (size_t)n;
        else if (n < 0 && errno == EINTR) continue;
        else return false;
    }
    return true;
}

static bool read_all(int fd, void* buf, size_t len)
{
    uint8_t* p = (uint8_t*)buf;
    size_t off = 0;
    while (off < len)
    {
        ssize_t n = read(fd, p + off, len - off);
        if (n > 0) off += (size_t)n;
        else if (n < 0 && errno == EINTR) continue;
        else return false;
    }
    return true;
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: bld_inproc_client SOCK REPS CWD ARG1 [ARG2...]\n");
        return 2;
    }
    const char* sock = argv[1];
    int reps = atoi(argv[2]);
    const char* cwd = argv[3];
    uint32_t link_argc = (uint32_t)(argc - 4);

    size_t cwd_len = strlen(cwd);
    size_t payload = 4u + cwd_len + 1u;
    for (uint32_t i = 0; i < link_argc; i += 1) payload += 4u + strlen(argv[4 + i]) + 1u;
    size_t total = sizeof(BldWireReq) + payload;
    uint8_t* pkt = malloc(total);
    BldWireReq req = { BUSTER_LD_MAGIC, 0u, link_argc, (uint32_t)payload };
    memcpy(pkt, &req, sizeof(req));
    size_t cur = sizeof(req);
    uint32_t cl = (uint32_t)cwd_len;
    memcpy(pkt + cur, &cl, 4u); cur += 4u;
    memcpy(pkt + cur, cwd, cwd_len + 1u); cur += cwd_len + 1u;
    for (uint32_t i = 0; i < link_argc; i += 1)
    {
        uint32_t al = (uint32_t)strlen(argv[4 + i]);
        memcpy(pkt + cur, &al, 4u); cur += 4u;
        memcpy(pkt + cur, argv[4 + i], al + 1u); cur += al + 1u;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    size_t slen = strlen(sock);
    memcpy(addr.sun_path, sock, slen + 1u);
    socklen_t alen = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + slen + 1u);

    uint64_t sum_ns = 0;
    for (int r = 0; r < reps; r += 1)
    {
        uint64_t t0 = now_ns();
        int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (fd < 0 || connect(fd, (const struct sockaddr*)&addr, alen) != 0)
        {
            perror("connect");
            return 1;
        }
        BldWireResp resp;
        if (!send_all(fd, pkt, total) || !read_all(fd, &resp, sizeof(resp)) || resp.magic != BUSTER_LD_MAGIC)
        {
            fprintf(stderr, "bld_inproc_client: wire error\n");
            close(fd);
            return 1;
        }
        if (resp.stderr_bytes > 0)
        {
            char* eb = malloc(resp.stderr_bytes + 1u);
            if (read_all(fd, eb, resp.stderr_bytes))
            {
                eb[resp.stderr_bytes] = '\0';
                fputs(eb, stderr);
            }
            free(eb);
        }
        close(fd);
        uint64_t dt = now_ns() - t0;
        sum_ns += dt;
        printf("BLD_INPROC\tr=%d\twall_ms=%.4f\trc=%d\n", r, (double)dt * 1e-6, resp.exit_code);
        if (resp.exit_code != 0) return resp.exit_code;
    }
    printf("BLD_INPROC_AVG\treps=%d\tavg_ms=%.4f\n", reps, (double)sum_ns * 1e-6 / (double)reps);
    free(pkt);
    return 0;
}
