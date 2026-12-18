#define _GNU_SOURCE
#include "wf_wire.h"
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static int cmp_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static int connect_unix(const char* sock)
{
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return -1;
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
        size_t n = strlen(sock);
        memcpy(addr.sun_path, sock, n + 1);
        alen = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + n + 1);
    }
    int rc;
    do { rc = connect(fd, (const struct sockaddr*)&addr, alen); } while (rc < 0 && errno == EINTR);
    if (rc != 0) { close(fd); return -1; }
    return fd;
}

static bool send_msg(int fd, const void* buf, size_t len, int attach_fd)
{
    const uint8_t* p = (const uint8_t*)buf;
    size_t off = 0;
    while (off < len)
    {
        ssize_t n;
        if (off == 0 && attach_fd >= 0)
        {
            struct iovec iov = { .iov_base = (void*)p, .iov_len = len };
            union { char buf[CMSG_SPACE(sizeof(int))]; struct cmsghdr align; } u;
            memset(&u, 0, sizeof(u));
            struct msghdr msg;
            memset(&msg, 0, sizeof(msg));
            msg.msg_iov = &iov;
            msg.msg_iovlen = 1;
            msg.msg_control = u.buf;
            msg.msg_controllen = sizeof(u.buf);
            struct cmsghdr* cm = CMSG_FIRSTHDR(&msg);
            cm->cmsg_level = SOL_SOCKET;
            cm->cmsg_type = SCM_RIGHTS;
            cm->cmsg_len = CMSG_LEN(sizeof(int));
            memcpy(CMSG_DATA(cm), &attach_fd, sizeof(int));
            n = sendmsg(fd, &msg, MSG_NOSIGNAL);
        }
        else
        {
            n = send(fd, p + off, len - off, MSG_NOSIGNAL);
        }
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

typedef struct InprocWorker
{
    const char* sock;
    int cpu;
    int nreq;
    bool keepalive;
    bool use_memfd;
    bool reuse_memfd;
    const uint8_t* packet;
    size_t packet_len;
    bool ok;
} InprocWorker;

static void* inproc_thread(void* argp)
{
    InprocWorker* w = (InprocWorker*)argp;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(w->cpu, &set);
    pthread_setaffinity_np(pthread_self(), sizeof(set), &set);

    int fd = w->keepalive ? connect_unix(w->sock) : -1;
    int fixed_mfd = (w->use_memfd && w->reuse_memfd) ? (int)syscall(SYS_memfd_create, "wf", 1u) : -1;
    w->ok = true;
    for (int i = 0; i < w->nreq; i += 1)
    {
        int cfd = w->keepalive ? fd : connect_unix(w->sock);
        if (cfd < 0) { w->ok = false; break; }
        int mfd = -1;
        if (w->use_memfd)
        {
            mfd = w->reuse_memfd ? fixed_mfd : (int)syscall(SYS_memfd_create, "wf", 1u);
        }
        WfWireResp resp;
        if (!send_msg(cfd, w->packet, w->packet_len, mfd) || !read_all(cfd, &resp, sizeof(resp)) || resp.magic != WF_WIRE_MAGIC)
        {
            w->ok = false;
            if (mfd >= 0 && !w->reuse_memfd) close(mfd);
            if (!w->keepalive) close(cfd);
            break;
        }
        if (mfd >= 0 && !w->reuse_memfd) close(mfd);
        if (!w->keepalive) close(cfd);
    }
    if (fixed_mfd >= 0) close(fixed_mfd);
    if (fd >= 0) close(fd);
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
    const char* mode = "inproc-keepalive";
    const char* sock = NULL;
    const char* client_bin = NULL;
    const char* cpu_spec = "2";
    const char* label = "ipc";
    int threads = 1;
    int total_reqs = 1336;
    int reps = 7;
    int warmup = 1;
    size_t payload_sz = 1024u;
    bool use_memfd = false;
    bool reuse_memfd = false;

    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) mode = argv[++i];
        else if (strcmp(argv[i], "--sock") == 0 && i + 1 < argc) sock = argv[++i];
        else if (strcmp(argv[i], "--client") == 0 && i + 1 < argc) client_bin = argv[++i];
        else if (strcmp(argv[i], "--cpus") == 0 && i + 1 < argc) cpu_spec = argv[++i];
        else if (strcmp(argv[i], "--threads") == 0 && i + 1 < argc) threads = atoi(argv[++i]);
        else if (strcmp(argv[i], "--reqs") == 0 && i + 1 < argc) total_reqs = atoi(argv[++i]);
        else if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc) reps = atoi(argv[++i]);
        else if (strcmp(argv[i], "--warmup") == 0 && i + 1 < argc) warmup = atoi(argv[++i]);
        else if (strcmp(argv[i], "--payload") == 0 && i + 1 < argc) payload_sz = (size_t)atoi(argv[++i]);
        else if (strcmp(argv[i], "--memfd") == 0) use_memfd = true;
        else if (strcmp(argv[i], "--reuse-memfd") == 0) { use_memfd = true; reuse_memfd = true; }
        else if (strcmp(argv[i], "--label") == 0 && i + 1 < argc) label = argv[++i];
    }

    if (sock == NULL)
    {
        fprintf(stderr, "usage: wf_ipc_bench --sock PATH|@NAME --mode inproc-keepalive|inproc-reconnect|spawn [--client BIN] [--threads N] [--reqs R] [--reps K] [--memfd] [--reuse-memfd]\n");
        return 2;
    }

    int cpus[32];
    int ncpus = parse_cpus(cpu_spec, cpus, 32);
    cpu_set_t set;
    CPU_ZERO(&set);
    for (int i = 0; i < ncpus; i += 1) CPU_SET(cpus[i], &set);
    sched_setaffinity(0, sizeof(set), &set);

    bool is_spawn = (strcmp(mode, "spawn") == 0);
    bool keepalive = (strcmp(mode, "inproc-keepalive") == 0);

    size_t pkt_len = sizeof(WfWireReq) + payload_sz;
    uint8_t* pkt = calloc(1u, pkt_len);
    WfWireReq req = {
        .magic = WF_WIRE_MAGIC,
        .kind = WF_REQ_COMPILE,
        .flags = (keepalive ? WF_FLAG_KEEPALIVE : 0u) | (use_memfd ? WF_FLAG_HAS_MEMFD : 0u),
        .argc = 1u,
        .payload_bytes = (uint32_t)payload_sz,
    };
    memcpy(pkt, &req, sizeof(req));

    /* Realistic ~1 KiB musl compile argv for spawn mode */
    char* spawn_argv[] = {
        (char*)client_bin, "-w", "-std=c99", "-nostdinc", "-ffreestanding", "-D_XOPEN_SOURCE=700",
        "-I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/arch/x86_64",
        "-I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/arch/generic",
        "-I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/musl-generated/obj/src/internal",
        "-I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src/include",
        "-I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src/internal",
        "-I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/musl-generated/obj/include",
        "-I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/include",
        "-c", "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src/string/strlen.c",
        "-o", "/dev/shm/census_stub.o", NULL,
    };

    if (is_spawn)
    {
        if (client_bin == NULL) { fprintf(stderr, "--client required for spawn mode\n"); return 2; }
        setenv("WF_SOCK", sock, 1);
        if (use_memfd) setenv("WF_MEMFD", "1", 1);
        else unsetenv("WF_MEMFD");
    }

    uint64_t* samples = calloc((size_t)reps, sizeof(uint64_t));
    long mf_sum = 0;

    for (int r = -warmup; r < reps; r += 1)
    {
        struct rusage ru0, ru1;
        getrusage(is_spawn ? RUSAGE_CHILDREN : RUSAGE_SELF, &ru0);
        uint64_t t0 = now_ns();

        if (!is_spawn)
        {
            if (threads == 1)
            {
                InprocWorker w = { sock, cpus[0], total_reqs, keepalive, use_memfd, reuse_memfd, pkt, pkt_len, false };
                inproc_thread(&w);
                if (!w.ok) { fprintf(stderr, "inproc failed\n"); return 1; }
            }
            else
            {
                pthread_t th[32];
                InprocWorker ws[32];
                int base = total_reqs / threads;
                int rem = total_reqs % threads;
                for (int i = 0; i < threads; i += 1)
                {
                    ws[i] = (InprocWorker){ sock, cpus[i % ncpus], base + (i < rem ? 1 : 0), keepalive, use_memfd, reuse_memfd, pkt, pkt_len, false };
                    pthread_create(&th[i], NULL, inproc_thread, &ws[i]);
                }
                for (int i = 0; i < threads; i += 1)
                {
                    pthread_join(th[i], NULL);
                    if (!ws[i].ok) { fprintf(stderr, "inproc thread %d failed\n", i); return 1; }
                }
            }
        }
        else
        {
            pid_t pids[32];
            for (int s = 0; s < threads; s += 1) pids[s] = -1;
            int next = 0, inflight = 0;
            while (next < total_reqs || inflight > 0)
            {
                while (inflight < threads && next < total_reqs)
                {
                    int slot = -1;
                    for (int s = 0; s < threads; s += 1) if (pids[s] < 0) { slot = s; break; }
                    if (slot < 0) break;
                    cpu_set_t sset;
                    CPU_ZERO(&sset);
                    CPU_SET(cpus[slot % ncpus], &sset);
                    sched_setaffinity(0, sizeof(sset), &sset);
                    pid_t pid = -1;
                    int rc = posix_spawn(&pid, client_bin, NULL, NULL, spawn_argv, environ);
                    if (rc != 0) { fprintf(stderr, "posix_spawn: %s\n", strerror(rc)); return 1; }
                    pids[slot] = pid;
                    inflight += 1;
                    next += 1;
                }
                if (ncpus > 1) sched_setaffinity(0, sizeof(set), &set);
                if (inflight > 0)
                {
                    int st = 0;
                    pid_t d = waitpid(-1, &st, 0);
                    if (d < 0) { if (errno == EINTR) continue; perror("waitpid"); return 1; }
                    for (int s = 0; s < threads; s += 1) if (pids[s] == d) { pids[s] = -1; inflight -= 1; break; }
                    if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) { fprintf(stderr, "client failed st=0x%x\n", st); return 1; }
                }
            }
        }

        uint64_t dt = now_ns() - t0;
        getrusage(is_spawn ? RUSAGE_CHILDREN : RUSAGE_SELF, &ru1);
        long dmf = ru1.ru_minflt - ru0.ru_minflt;
        if (r >= 0)
        {
            samples[r] = dt;
            mf_sum += dmf;
            printf("SAMPLE\t%s\tr=%d\twall_ms=%.4f\tus_per_req=%.3f\tminflt=%ld\n",
                   label, r, (double)dt * 1e-6, (double)dt * 1e-3 / (double)total_reqs, dmf);
        }
    }

    qsort(samples, (size_t)reps, sizeof(uint64_t), cmp_u64);
    uint64_t med = samples[reps / 2];
    printf("SUMMARY\t%s\tmode=%s\tthreads=%d\treqs=%d\tmed_ms=%.4f\tmin_ms=%.4f\tmax_ms=%.4f\tmed_us_per_req=%.3f\tavg_minflt=%.1f\n",
           label, mode, threads, total_reqs,
           (double)med * 1e-6, (double)samples[0] * 1e-6, (double)samples[reps - 1] * 1e-6,
           (double)med * 1e-3 / (double)total_reqs, (double)mf_sum / (double)reps);
    free(samples);
    free(pkt);
    return 0;
}
