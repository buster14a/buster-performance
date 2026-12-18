#define _GNU_SOURCE
#include "wf_wire.h"
#include <errno.h>
#include <pthread.h>
#include <sched.h>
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

typedef struct ReqItem
{
    uint8_t* pkt;
    size_t pkt_len;
} ReqItem;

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

static ReqItem* load_reqs(const char* path, uint32_t flags, size_t* out_n)
{
    FILE* f = fopen(path, "r");
    if (!f) { perror(path); exit(1); }
    size_t cap = 64u, count = 0u;
    ReqItem* arr = calloc(cap, sizeof(ReqItem));
    char* line = NULL;
    size_t lcap = 0u;
    ssize_t r;
    while ((r = getline(&line, &lcap, f)) > 0)
    {
        while (r > 0 && (line[r - 1] == '\n' || line[r - 1] == '\r')) line[--r] = '\0';
        if (r == 0 || line[0] == '#') continue;
        if (count == cap) { cap *= 2u; arr = realloc(arr, cap * sizeof(ReqItem)); }

        /* Format: cwd\targv0\targv1\t... (argv0 is skipped as binary name; argv1.. are compiler flags) */
        char* fields[4096];
        int nf = 0;
        char* tok = line;
        for (;;)
        {
            char* tab = strchr(tok, '\t');
            if (tab) *tab = '\0';
            if (nf < 4096) fields[nf++] = tok;
            if (!tab) break;
            tok = tab + 1;
        }
        if (nf < 3) continue;
        const char* cwd = fields[0];
        uint32_t send_argc = (uint32_t)(nf - 2);
        size_t cwd_len = strlen(cwd);
        size_t payload = 4u + cwd_len + 1u;
        for (uint32_t i = 0; i < send_argc; i += 1) payload += 4u + strlen(fields[2 + i]) + 1u;
        size_t total = sizeof(WfWireReq) + payload;
        uint8_t* pkt = malloc(total);
        WfWireReq req = {
            .magic = WF_WIRE_MAGIC,
            .kind = WF_REQ_COMPILE,
            .flags = flags,
            .argc = send_argc,
            .payload_bytes = (uint32_t)payload,
        };
        memcpy(pkt, &req, sizeof(req));
        size_t cur = sizeof(req);
        uint32_t cl32 = (uint32_t)cwd_len;
        memcpy(pkt + cur, &cl32, 4u); cur += 4u;
        memcpy(pkt + cur, cwd, cwd_len + 1u); cur += cwd_len + 1u;
        for (uint32_t i = 0; i < send_argc; i += 1)
        {
            size_t al = strlen(fields[2 + i]);
            uint32_t al32 = (uint32_t)al;
            memcpy(pkt + cur, &al32, 4u); cur += 4u;
            memcpy(pkt + cur, fields[2 + i], al + 1u); cur += al + 1u;
        }
        arr[count].pkt = pkt;
        arr[count].pkt_len = total;
        count += 1u;
    }
    free(line);
    fclose(f);
    *out_n = count;
    return arr;
}

typedef struct DrvCtx
{
    const char* sock;
    const ReqItem* reqs;
    size_t nreqs;
    _Atomic size_t cursor;
    bool keepalive;
    bool static_shard;
    int nthreads;
    int cpus[32];
    int ncpus;
} DrvCtx;

typedef struct DrvWorker
{
    DrvCtx* ctx;
    int tid;
    bool ok;
    uint64_t sum_reset_ns;
    uint64_t sum_compile_ns;
    uint64_t sum_write_ns;
    uint64_t sum_statx_ns;
    uint64_t sum_elf_bytes;
    uint64_t done_cnt;
} DrvWorker;

static void* drv_thread(void* argp)
{
    DrvWorker* w = (DrvWorker*)argp;
    DrvCtx* c = w->ctx;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(c->cpus[w->tid % c->ncpus], &set);
    pthread_setaffinity_np(pthread_self(), sizeof(set), &set);

    int fd = c->keepalive ? connect_unix(c->sock) : -1;
    w->ok = true;
    char ebuf[4096];

    size_t static_idx = (size_t)w->tid;
    for (;;)
    {
        size_t idx;
        if (c->static_shard)
        {
            if (static_idx >= c->nreqs) break;
            idx = static_idx;
            static_idx += (size_t)c->nthreads;
        }
        else
        {
            idx = atomic_fetch_add(&c->cursor, 1u);
            if (idx >= c->nreqs) break;
        }

        int cfd = c->keepalive ? fd : connect_unix(c->sock);
        if (cfd < 0) { w->ok = false; break; }
        WfWireResp resp;
        if (!send_all(cfd, c->reqs[idx].pkt, c->reqs[idx].pkt_len) ||
            !read_all(cfd, &resp, sizeof(resp)) || resp.magic != WF_WIRE_MAGIC)
        {
            w->ok = false;
            if (!c->keepalive) close(cfd);
            break;
        }
        if (resp.stderr_bytes != 0u)
        {
            size_t rem = resp.stderr_bytes;
            while (rem > 0)
            {
                size_t ch = rem < sizeof(ebuf) - 1u ? rem : sizeof(ebuf) - 1u;
                if (!read_all(cfd, ebuf, ch)) { w->ok = false; break; }
                ebuf[ch] = '\0';
                fputs(ebuf, stderr);
                rem -= ch;
            }
        }
        if (!c->keepalive) close(cfd);
        if (resp.exit_code != 0)
        {
            fprintf(stderr, "wf_warm_driver: req %zu failed rc=%d\n", idx, resp.exit_code);
            w->ok = false;
            break;
        }
        w->sum_reset_ns += resp.reset_ns;
        w->sum_compile_ns += resp.compile_ns;
        w->sum_write_ns += resp.write_ns;
        w->sum_statx_ns += resp.statx_ns;
        w->sum_elf_bytes += resp.elf_bytes;
        w->done_cnt += 1u;
    }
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
    const char* sock = NULL;
    const char* cmd_file = NULL;
    const char* cpu_spec = "2";
    const char* label = "warm";
    int threads = 1;
    int reps = 7;
    int warmup = 2;
    bool keepalive = true;
    bool statx_val = false;
    bool no_write = false;
    bool static_shard = false;
    bool send_stop = false;

    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--sock") == 0 && i + 1 < argc) sock = argv[++i];
        else if (strcmp(argv[i], "--cmd-file") == 0 && i + 1 < argc) cmd_file = argv[++i];
        else if (strcmp(argv[i], "--cpus") == 0 && i + 1 < argc) cpu_spec = argv[++i];
        else if (strcmp(argv[i], "--threads") == 0 && i + 1 < argc) threads = atoi(argv[++i]);
        else if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc) reps = atoi(argv[++i]);
        else if (strcmp(argv[i], "--warmup") == 0 && i + 1 < argc) warmup = atoi(argv[++i]);
        else if (strcmp(argv[i], "--reconnect") == 0) keepalive = false;
        else if (strcmp(argv[i], "--statx") == 0) statx_val = true;
        else if (strcmp(argv[i], "--no-write") == 0) no_write = true;
        else if (strcmp(argv[i], "--static-shard") == 0) static_shard = true;
        else if (strcmp(argv[i], "--stop") == 0) send_stop = true;
        else if (strcmp(argv[i], "--label") == 0 && i + 1 < argc) label = argv[++i];
    }

    if (sock == NULL) return 2;
    if (send_stop)
    {
        int fd = connect_unix(sock);
        if (fd < 0) return 1;
        WfWireReq req = { .magic = WF_WIRE_MAGIC, .kind = WF_REQ_STOP };
        WfWireResp resp;
        send_all(fd, &req, sizeof(req));
        read_all(fd, &resp, sizeof(resp));
        close(fd);
        return 0;
    }

    if (cmd_file == NULL) return 2;
    uint32_t flags = (keepalive ? WF_FLAG_KEEPALIVE : 0u) |
                     (statx_val ? WF_FLAG_STATX_VAL : 0u) |
                     (no_write ? WF_FLAG_NO_WRITE : 0u);
    size_t nreqs = 0u;
    ReqItem* reqs = load_reqs(cmd_file, flags, &nreqs);

    DrvCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.sock = sock;
    ctx.reqs = reqs;
    ctx.nreqs = nreqs;
    ctx.keepalive = keepalive;
    ctx.static_shard = static_shard;
    ctx.nthreads = threads;
    ctx.ncpus = parse_cpus(cpu_spec, ctx.cpus, 32);

    uint64_t* wall = calloc((size_t)reps, sizeof(uint64_t));
    uint64_t acc_reset = 0, acc_comp = 0, acc_write = 0, acc_statx = 0, last_elf_bytes = 0;

    for (int r = -warmup; r < reps; r += 1)
    {
        atomic_store(&ctx.cursor, 0u);
        pthread_t th[32];
        DrvWorker ws[32];
        memset(ws, 0, sizeof(ws));
        uint64_t t0 = now_ns();
        if (threads == 1)
        {
            ws[0].ctx = &ctx;
            ws[0].tid = 0;
            drv_thread(&ws[0]);
            if (!ws[0].ok) return 1;
        }
        else
        {
            for (int i = 0; i < threads; i += 1)
            {
                ws[i].ctx = &ctx;
                ws[i].tid = i;
                pthread_create(&th[i], NULL, drv_thread, &ws[i]);
            }
            for (int i = 0; i < threads; i += 1)
            {
                pthread_join(th[i], NULL);
                if (!ws[i].ok) return 1;
            }
        }
        uint64_t dt = now_ns() - t0;
        uint64_t sr = 0, sc = 0, sw = 0, sx = 0, sb = 0;
        for (int i = 0; i < threads; i += 1)
        {
            sr += ws[i].sum_reset_ns;
            sc += ws[i].sum_compile_ns;
            sw += ws[i].sum_write_ns;
            sx += ws[i].sum_statx_ns;
            sb += ws[i].sum_elf_bytes;
        }
        if (r < 0)
        {
            printf("WARMUP\t%s\tw=%d\twall_ms=%.4f\treset_ms=%.4f\tcompile_ms=%.4f\twrite_ms=%.4f\tstatx_ms=%.4f\telf_bytes=%llu\n",
                   label, r + warmup, (double)dt * 1e-6, (double)sr * 1e-6, (double)sc * 1e-6,
                   (double)sw * 1e-6, (double)sx * 1e-6, (unsigned long long)sb);
        }
        else
        {
            wall[r] = dt;
            acc_reset += sr;
            acc_comp += sc;
            acc_write += sw;
            acc_statx += sx;
            last_elf_bytes = sb;
            printf("SAMPLE\t%s\tr=%d\twall_ms=%.4f\treset_ms=%.4f\tcompile_ms=%.4f\twrite_ms=%.4f\tstatx_ms=%.4f\telf_bytes=%llu\n",
                   label, r, (double)dt * 1e-6, (double)sr * 1e-6, (double)sc * 1e-6,
                   (double)sw * 1e-6, (double)sx * 1e-6, (unsigned long long)sb);
        }
        fflush(stdout);
    }

    qsort(wall, (size_t)reps, sizeof(uint64_t), cmp_u64);
    printf("SUMMARY\t%s\treqs=%zu\tthreads=%d\treps=%d\tmed_ms=%.4f\tp25_ms=%.4f\tp75_ms=%.4f\tmin_ms=%.4f\tmax_ms=%.4f\tavg_reset_ms=%.4f\tavg_compile_ms=%.4f\tavg_write_ms=%.4f\tavg_statx_ms=%.4f\telf_bytes=%llu\n",
           label, nreqs, threads, reps,
           (double)wall[reps / 2] * 1e-6, (double)wall[reps / 4] * 1e-6, (double)wall[(reps * 3) / 4] * 1e-6,
           (double)wall[0] * 1e-6, (double)wall[reps - 1] * 1e-6,
           (double)acc_reset * 1e-6 / (double)reps,
           (double)acc_comp * 1e-6 / (double)reps,
           (double)acc_write * 1e-6 / (double)reps,
           (double)acc_statx * 1e-6 / (double)reps,
           (unsigned long long)last_elf_bytes);
    fflush(stdout);
    return 0;
}
