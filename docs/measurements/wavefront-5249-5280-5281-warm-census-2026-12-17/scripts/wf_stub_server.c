#define _GNU_SOURCE
#include "wf_wire.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t g_stop = 0;
static _Atomic int g_listen_fd = -1;
static int g_spin_us = 0;

static void on_sig(int s)
{
    (void)s;
    g_stop = 1;
    int fd = atomic_exchange(&g_listen_fd, -1);
    if (fd >= 0)
    {
        shutdown(fd, SHUT_RDWR);
        close(fd);
    }
    _exit(0);
}

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static bool recv_req(int fd, WfWireReq* req, uint8_t* buf, size_t cap, int* out_fd)
{
    *out_fd = -1;
    struct iovec iov = { .iov_base = req, .iov_len = sizeof(*req) };
    union { char buf[CMSG_SPACE(sizeof(int))]; struct cmsghdr align; } u;
    memset(&u, 0, sizeof(u));
    struct msghdr msg;
    memset(&msg, 0, sizeof(msg));
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    msg.msg_control = u.buf;
    msg.msg_controllen = sizeof(u.buf);

    size_t got = 0;
    while (got < sizeof(*req))
    {
        ssize_t n;
        if (got == 0)
        {
            n = recvmsg(fd, &msg, 0);
            if (n > 0)
            {
                for (struct cmsghdr* cm = CMSG_FIRSTHDR(&msg); cm != NULL; cm = CMSG_NXTHDR(&msg, cm))
                {
                    if (cm->cmsg_level == SOL_SOCKET && cm->cmsg_type == SCM_RIGHTS && cm->cmsg_len >= CMSG_LEN(sizeof(int)))
                    {
                        memcpy(out_fd, CMSG_DATA(cm), sizeof(int));
                    }
                }
            }
        }
        else
        {
            n = read(fd, (uint8_t*)req + got, sizeof(*req) - got);
        }
        if (n > 0) got += (size_t)n;
        else if (n < 0 && errno == EINTR) continue;
        else return false;
    }

    if (req->magic != WF_WIRE_MAGIC || req->payload_bytes > cap)
    {
        if (*out_fd >= 0) { close(*out_fd); *out_fd = -1; }
        return false;
    }

    size_t pgot = 0;
    while (pgot < req->payload_bytes)
    {
        ssize_t n = read(fd, buf + pgot, req->payload_bytes - pgot);
        if (n > 0) pgot += (size_t)n;
        else if (n < 0 && errno == EINTR) continue;
        else
        {
            if (*out_fd >= 0) { close(*out_fd); *out_fd = -1; }
            return false;
        }
    }
    return true;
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

typedef struct WorkerArg
{
    int cpu;
    int lfd;
} WorkerArg;

static void* worker_main(void* argp)
{
    WorkerArg* a = (WorkerArg*)argp;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(a->cpu, &set);
    pthread_setaffinity_np(pthread_self(), sizeof(set), &set);

    uint8_t* buf = malloc(65536u);
    while (!g_stop)
    {
        int cfd = -1;
        if (g_spin_us > 0)
        {
            uint64_t deadline = now_ns() + (uint64_t)g_spin_us * 1000ull;
            while (!g_stop)
            {
                cfd = accept4(a->lfd, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);
                if (cfd >= 0)
                {
                    int fl = fcntl(cfd, F_GETFL, 0);
                    fcntl(cfd, F_SETFL, fl & ~O_NONBLOCK);
                    break;
                }
                if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) break;
                if (now_ns() >= deadline)
                {
                    struct pollfd pfd = { .fd = a->lfd, .events = POLLIN };
                    poll(&pfd, 1, 200);
                    deadline = now_ns() + (uint64_t)g_spin_us * 1000ull;
                }
                else
                {
                    __builtin_ia32_pause();
                }
            }
        }
        else
        {
            cfd = accept4(a->lfd, NULL, NULL, SOCK_CLOEXEC);
        }
        if (cfd < 0)
        {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) continue;
            break;
        }

        for (;;)
        {
            WfWireReq req;
            int rfd = -1;
            if (!recv_req(cfd, &req, buf, 65536u, &rfd)) break;
            if (rfd >= 0) close(rfd);
            WfWireResp resp = { .magic = WF_WIRE_MAGIC, .exit_code = 0 };
            if (req.kind == WF_REQ_STOP)
            {
                send_all(cfd, &resp, sizeof(resp));
                g_stop = 1;
                int lfd = atomic_exchange(&g_listen_fd, -1);
                if (lfd >= 0) close(lfd);
                break;
            }
            if (!send_all(cfd, &resp, sizeof(resp))) break;
            if ((req.flags & WF_FLAG_KEEPALIVE) == 0u) break;
        }
        close(cfd);
    }
    free(buf);
    return NULL;
}

static int parse_cpus(const char* spec, int* out, int max_out)
{
    int n = 0;
    const char* p = spec;
    while (*p != '\0' && n < max_out)
    {
        char* end = NULL;
        long a = strtol(p, &end, 10);
        if (end == p) break;
        if (*end == '-')
        {
            long b = strtol(end + 1, &end, 10);
            for (long c = a; c <= b && n < max_out; c += 1) out[n++] = (int)c;
        }
        else out[n++] = (int)a;
        p = (*end == ',') ? (end + 1) : end;
    }
    return n;
}

int main(int argc, char** argv)
{
    const char* sock = NULL;
    const char* cpu_spec = "2";
    int workers = 1;
    const char* ready_file = NULL;

    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--sock") == 0 && i + 1 < argc) sock = argv[++i];
        else if (strcmp(argv[i], "--cpus") == 0 && i + 1 < argc) cpu_spec = argv[++i];
        else if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) workers = atoi(argv[++i]);
        else if (strcmp(argv[i], "--spin-us") == 0 && i + 1 < argc) g_spin_us = atoi(argv[++i]);
        else if (strcmp(argv[i], "--ready") == 0 && i + 1 < argc) ready_file = argv[++i];
    }
    if (sock == NULL || workers < 1 || workers > 32)
    {
        fprintf(stderr, "usage: wf_stub_server --sock PATH|@NAME [--workers N] [--cpus 2|0-7] [--spin-us N] [--ready FILE]\n");
        return 2;
    }

    int cpus[32];
    int ncpus = parse_cpus(cpu_spec, cpus, 32);
    if (ncpus < 1) return 2;

    signal(SIGPIPE, SIG_IGN);
    signal(SIGTERM, on_sig);
    signal(SIGINT, on_sig);

    int lfd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | (g_spin_us > 0 ? SOCK_NONBLOCK : 0), 0);
    if (lfd < 0) { perror("socket"); return 1; }
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    socklen_t alen = 0;
    if (sock[0] == '@')
    {
        size_t n = strlen(sock + 1);
        addr.sun_path[0] = '\0';
        memcpy(addr.sun_path + 1, sock + 1, n);
        alen = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + n);
    }
    else
    {
        unlink(sock);
        size_t n = strlen(sock);
        memcpy(addr.sun_path, sock, n + 1);
        alen = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + n + 1);
    }
    if (bind(lfd, (const struct sockaddr*)&addr, alen) != 0 || listen(lfd, 256) != 0)
    {
        perror("bind/listen");
        close(lfd);
        return 1;
    }
    atomic_store(&g_listen_fd, lfd);

    pthread_t th[32];
    WorkerArg args[32];
    for (int i = 0; i < workers; i += 1)
    {
        args[i].cpu = cpus[i % ncpus];
        args[i].lfd = lfd;
        if (pthread_create(&th[i], NULL, worker_main, &args[i]) != 0)
        {
            perror("pthread_create");
            return 1;
        }
    }
    if (ready_file != NULL)
    {
        FILE* f = fopen(ready_file, "w");
        if (f != NULL) { fprintf(f, "ready %d\n", (int)getpid()); fclose(f); }
    }
    for (int i = 0; i < workers; i += 1) pthread_join(th[i], NULL);
    if (sock[0] != '@') unlink(sock);
    return 0;
}
