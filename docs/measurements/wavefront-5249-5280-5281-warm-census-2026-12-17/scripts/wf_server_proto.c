#define _GNU_SOURCE
#define BUSTER_WF_ENABLE_TRACE 0
#include "buster/compiler/c_wavefront.c"
#include "wf_cli.c"
#include "wf_wire.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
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
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static volatile sig_atomic_t g_stop = 0;
static _Atomic int g_listen_fd = -1;
static pthread_mutex_t g_cwd_mu = PTHREAD_MUTEX_INITIALIZER;
static char g_proc_cwd[PATH_MAX];
static int g_spin_us = 0;
static bool g_force_statx = false;
static bool g_no_preamble_pool = false;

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
}

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static bool recv_req(int fd, WfWireReq* req, uint8_t** buf_io, size_t* cap_io, int* out_fd)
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

    if (req->magic != WF_WIRE_MAGIC || req->payload_bytes > WF_WIRE_MAX_PAYLOAD || req->argc > WF_WIRE_MAX_ARGC)
    {
        if (*out_fd >= 0) { close(*out_fd); *out_fd = -1; }
        return false;
    }

    if (req->payload_bytes > *cap_io)
    {
        size_t ncap = *cap_io ? *cap_io : 65536u;
        while (ncap < req->payload_bytes) ncap *= 2u;
        uint8_t* nb = realloc(*buf_io, ncap);
        if (nb == NULL)
        {
            if (*out_fd >= 0) { close(*out_fd); *out_fd = -1; }
            return false;
        }
        *buf_io = nb;
        *cap_io = ncap;
    }

    size_t pgot = 0;
    while (pgot < req->payload_bytes)
    {
        ssize_t n = read(fd, (*buf_io) + pgot, req->payload_bytes - pgot);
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

static uint64_t hash_cli_cfg(const WfCli* cli)
{
    uint64_t h = 14695981039346656037ull;
    #define HMIX(v) do { h ^= (uint64_t)(v); h *= 1099511628211ull; } while (0)
    #define HSTR(s) do { if (s) { for (const char* _p = (s); *_p; _p++) { HMIX((uint8_t)*_p); } } HMIX(0xffu); } while (0)
    HMIX(cli->nostdinc);
    HMIX(cli->strict_ansi);
    HMIX(cli->freestanding);
    HMIX(cli->pthread);
    HMIX(cli->dep_write);
    HMIX(cli->dep_user_only);
    HSTR(cli->std_define);
    HMIX(cli->dir_count);
    for (uint32_t i = 0; i < cli->dir_count; i++) { HMIX(cli->dir_kinds[i]); HSTR(cli->dirs[i]); }
    HMIX(cli->define_count);
    for (uint32_t i = 0; i < cli->define_count; i++) HSTR(cli->defines[i]);
    HMIX(cli->undef_count);
    for (uint32_t i = 0; i < cli->undef_count; i++) HSTR(cli->undefs[i]);
    HMIX(cli->include_count);
    for (uint32_t i = 0; i < cli->include_count; i++) HSTR(cli->includes[i]);
    #undef HSTR
    #undef HMIX
    return h;
}

typedef struct WfWorker
{
    int id;
    int cpu;
    int lfd;
    WfEngine* eng;
    bool has_compiled;
    bool has_cfg;
    uint64_t cfg_hash;
    char cfg_str_buf[65536];
    uint64_t req_count;
    uint64_t statx_calls;
} WfWorker;

static void apply_cli_persistent(WfWorker* w, WfCli* cli)
{
    size_t pos = 0;
    #define COPY_STR(dst, src) do { \
        if (src != NULL) { \
            size_t _l = strlen(src) + 1u; \
            if (pos + _l <= sizeof(w->cfg_str_buf)) { \
                memcpy(w->cfg_str_buf + pos, src, _l); \
                dst = w->cfg_str_buf + pos; \
                pos += _l; \
            } else { dst = src; } \
        } \
    } while (0)

    if (cli->std_define != NULL) COPY_STR(cli->std_define, cli->std_define);
    for (uint32_t i = 0; i < cli->dir_count; i++) COPY_STR(cli->dirs[i], cli->dirs[i]);
    for (uint32_t i = 0; i < cli->define_count; i++) COPY_STR(cli->defines[i], cli->defines[i]);
    for (uint32_t i = 0; i < cli->undef_count; i++) COPY_STR(cli->undefs[i], cli->undefs[i]);
    for (uint32_t i = 0; i < cli->include_count; i++) COPY_STR(cli->includes[i], cli->includes[i]);
    #undef COPY_STR

    wf_cli_apply(cli, w->eng);
    w->eng->pp_sys_dirs_inited = false;
    w->has_cfg = true;
}

static uint64_t run_statx_validation(WfWorker* w)
{
    uint64_t t0 = now_ns();
    WfEngine* eng = w->eng;
    struct statx stx;
    /* Validate every -I/system directory searched + every header file recorded in hdr_cache. */
    for (uint32_t i = 0u; i < eng->inc_dir_count; i += 1u)
    {
        if (eng->inc_dirs[i] != NULL)
        {
            (void)syscall(SYS_statx, AT_FDCWD, eng->inc_dirs[i], 0, STATX_INO | STATX_CTIME, &stx);
            w->statx_calls += 1u;
        }
    }
    char pbuf[PATH_MAX];
    for (uint32_t i = 0u; i < eng->hdr_cache_count; i += 1u)
    {
        const WfHdrCacheEntry* ce = &eng->hdr_cache[i];
        if (ce->path_len > 0u && ce->path_len < sizeof(pbuf))
        {
            memcpy(pbuf, eng->src_arena + ce->path_off, ce->path_len);
            pbuf[ce->path_len] = '\0';
            (void)syscall(SYS_statx, AT_FDCWD, pbuf, 0, STATX_INO | STATX_SIZE | STATX_CTIME, &stx);
            w->statx_calls += 1u;
        }
    }
    return now_ns() - t0;
}

static void handle_compile(WfWorker* w, const WfWireReq* req, uint8_t* payload, int rfd, WfWireResp* resp, char* err_buf, size_t err_cap)
{
    memset(resp, 0, sizeof(*resp));
    resp->magic = WF_WIRE_MAGIC;
    resp->exit_code = 1;
    err_buf[0] = '\0';

    if (rfd >= 0) close(rfd);

    size_t cursor = 0;
    if (req->payload_bytes < 5u)
    {
        snprintf(err_buf, err_cap, "wf-server: truncated payload\n");
        resp->stderr_bytes = (uint32_t)strlen(err_buf);
        return;
    }
    uint32_t cwd_len = 0;
    memcpy(&cwd_len, payload, 4u);
    cursor += 4u;
    if (cursor + (size_t)cwd_len + 1u > req->payload_bytes || payload[cursor + cwd_len] != 0)
    {
        snprintf(err_buf, err_cap, "wf-server: bad cwd\n");
        resp->stderr_bytes = (uint32_t)strlen(err_buf);
        return;
    }
    const char* req_cwd = (const char*)(payload + cursor);
    cursor += (size_t)cwd_len + 1u;

    char* argv_arr[WF_WIRE_MAX_ARGC + 2u];
    argv_arr[0] = (char*)"buster-wf-cc";
    uint32_t argc = 1u;
    for (uint32_t i = 0u; i < req->argc; i += 1u)
    {
        if (cursor + 4u > req->payload_bytes)
        {
            snprintf(err_buf, err_cap, "wf-server: bad argv len\n");
            resp->stderr_bytes = (uint32_t)strlen(err_buf);
            return;
        }
        uint32_t al = 0u;
        memcpy(&al, payload + cursor, 4u);
        cursor += 4u;
        if (cursor + (size_t)al + 1u > req->payload_bytes || payload[cursor + al] != 0)
        {
            snprintf(err_buf, err_cap, "wf-server: bad argv str\n");
            resp->stderr_bytes = (uint32_t)strlen(err_buf);
            return;
        }
        argv_arr[argc++] = (char*)(payload + cursor);
        cursor += (size_t)al + 1u;
    }
    argv_arr[argc] = NULL;

    if (req_cwd[0] != '\0' && strcmp(req_cwd, ".") != 0)
    {
        if (strcmp(g_proc_cwd, req_cwd) != 0)
        {
            pthread_mutex_lock(&g_cwd_mu);
            if (strcmp(g_proc_cwd, req_cwd) != 0)
            {
                if (chdir(req_cwd) == 0 && cwd_len < sizeof(g_proc_cwd))
                {
                    memcpy(g_proc_cwd, req_cwd, cwd_len + 1u);
                }
            }
            pthread_mutex_unlock(&g_cwd_mu);
        }
    }

    WfCli cli;
    memset(&cli, 0, sizeof(cli));
    cli.tool = "wf-server";
    for (int i = 1; i < (int)argc; i += 1)
    {
        wf_cli_take(&cli, (int)argc, argv_arr, &i);
    }
    if (!wf_cli_check(&cli) || cli.in_count != 1u)
    {
        snprintf(err_buf, err_cap, "wf-server: invalid cli (in_count=%u err=%u)\n", cli.in_count, cli.error_count);
        resp->stderr_bytes = (uint32_t)strlen(err_buf);
        return;
    }

    const uint64_t chash = hash_cli_cfg(&cli);
    const bool cfg_changed = !w->has_cfg || chash != w->cfg_hash;

    uint64_t t_r0 = now_ns();
    if (cfg_changed)
    {
        apply_cli_persistent(w, &cli);
        w->cfg_hash = chash;
    }
    if (w->has_compiled)
    {
        wf_engine_reset_warm(w->eng);
    }
    uint64_t t_r1 = now_ns();
    resp->reset_ns = t_r1 - t_r0;

    char obuf[1024];
    const char* dst_o = cli.out_path;
    if (dst_o == NULL)
    {
        const char* slash = strrchr(cli.in_files[0], '/');
        const char* base = slash != NULL ? slash + 1 : cli.in_files[0];
        size_t blen = strlen(base);
        if (blen >= 2u && base[blen - 2u] == '.' && base[blen - 1u] == 'c') blen -= 2u;
        snprintf(obuf, sizeof(obuf), "%.*s.o", (int)blen, base);
        dst_o = obuf;
    }

    uint64_t t_c0 = now_ns();
    const bool built = wf_compile_unit_pooled(w->eng, cli.in_files[0], false);
    uint64_t t_c1 = now_ns();
    resp->compile_ns = t_c1 - t_c0;
    w->has_compiled = true;

    if (!built)
    {
        snprintf(err_buf, err_cap, "fatal error: wavefront compile failed (%s): %s\n",
                 cli.in_files[0], w->eng->fail_reason ? w->eng->fail_reason : "unknown");
        resp->stderr_bytes = (uint32_t)strlen(err_buf);
        return;
    }

    resp->elf_bytes = w->eng->elf_out_size;

    uint64_t t_w0 = now_ns();
    bool wrote = true;
    if ((req->flags & WF_FLAG_NO_WRITE) == 0u)
    {
        wrote = wf_write_elf_file(w->eng, dst_o);
    }
    uint64_t t_w1 = now_ns();
    resp->write_ns = t_w1 - t_w0;

    if (!wrote)
    {
        snprintf(err_buf, err_cap, "fatal error: write elf failed (%s)\n", dst_o);
        resp->stderr_bytes = (uint32_t)strlen(err_buf);
        return;
    }

    if (g_force_statx || (req->flags & WF_FLAG_STATX_VAL) != 0u)
    {
        resp->statx_ns = run_statx_validation(w);
    }

    w->req_count += 1u;
    resp->exit_code = 0;
}

static void* worker_main(void* argp)
{
    WfWorker* w = (WfWorker*)argp;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(w->cpu, &set);
    pthread_setaffinity_np(pthread_self(), sizeof(set), &set);

    w->eng = calloc(1u, sizeof(WfEngine));
    if (w->eng == NULL || !wf_engine_init_ex(w->eng, BUSTER_WF_SLAB_BYTES, BUSTER_WF_INIT_BATCH))
    {
        fprintf(stderr, "wf-server worker %d: engine init failed\n", w->id);
        return NULL;
    }
    w->eng->elf_direct_data = true;
    w->eng->batch_mode = true;
    w->eng->hdr_compose = true;
    w->eng->pre_pool_off = g_no_preamble_pool;

    uint8_t* payload = malloc(65536u);
    size_t payload_cap = 65536u;
    char err_buf[4096];

    while (!g_stop)
    {
        int cfd = -1;
        if (g_spin_us > 0)
        {
            uint64_t deadline = now_ns() + (uint64_t)g_spin_us * 1000ull;
            while (!g_stop)
            {
                cfd = accept4(w->lfd, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);
                if (cfd >= 0)
                {
                    int fl = fcntl(cfd, F_GETFL, 0);
                    fcntl(cfd, F_SETFL, fl & ~O_NONBLOCK);
                    break;
                }
                if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) break;
                if (now_ns() >= deadline)
                {
                    struct pollfd pfd = { .fd = w->lfd, .events = POLLIN };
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
            cfd = accept4(w->lfd, NULL, NULL, SOCK_CLOEXEC);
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
            if (!recv_req(cfd, &req, &payload, &payload_cap, &rfd)) break;
            if (req.kind == WF_REQ_PING)
            {
                if (rfd >= 0) close(rfd);
                WfWireResp resp = { .magic = WF_WIRE_MAGIC, .exit_code = 0 };
                if (!send_all(cfd, &resp, sizeof(resp))) break;
            }
            else if (req.kind == WF_REQ_STOP)
            {
                if (rfd >= 0) close(rfd);
                WfWireResp resp = { .magic = WF_WIRE_MAGIC, .exit_code = 0 };
                send_all(cfd, &resp, sizeof(resp));
                g_stop = 1;
                int lfd = atomic_exchange(&g_listen_fd, -1);
                if (lfd >= 0)
                {
                    shutdown(lfd, SHUT_RDWR);
                    close(lfd);
                }
                break;
            }
            else if (req.kind == WF_REQ_COMPILE)
            {
                WfWireResp resp;
                handle_compile(w, &req, payload, rfd, &resp, err_buf, sizeof(err_buf));
                if (!send_all(cfd, &resp, sizeof(resp))) break;
                if (resp.stderr_bytes != 0u && !send_all(cfd, err_buf, resp.stderr_bytes)) break;
            }
            if ((req.flags & WF_FLAG_KEEPALIVE) == 0u) break;
        }
        close(cfd);
    }

    free(payload);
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
    const char* ready_file = NULL;
    const char* stats_file = NULL;
    int workers = 1;
    bool thp_off = false;

    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--sock") == 0 && i + 1 < argc) sock = argv[++i];
        else if (strcmp(argv[i], "--cpus") == 0 && i + 1 < argc) cpu_spec = argv[++i];
        else if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) workers = atoi(argv[++i]);
        else if (strcmp(argv[i], "--spin-us") == 0 && i + 1 < argc) g_spin_us = atoi(argv[++i]);
        else if (strcmp(argv[i], "--ready") == 0 && i + 1 < argc) ready_file = argv[++i];
        else if (strcmp(argv[i], "--stats") == 0 && i + 1 < argc) stats_file = argv[++i];
        else if (strcmp(argv[i], "--thp-off") == 0) thp_off = true;
        else if (strcmp(argv[i], "--validate-statx") == 0) g_force_statx = true;
        else if (strcmp(argv[i], "--no-preamble-pool") == 0) g_no_preamble_pool = true;
    }
    if (sock == NULL || workers < 1 || workers > 16)
    {
        fprintf(stderr, "usage: wf_server_proto --sock PATH|@NAME [--workers N] [--cpus 2|0-7] [--thp-off] [--validate-statx] [--ready FILE] [--stats FILE]\n");
        return 2;
    }

    if (thp_off)
    {
        if (prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) != 0) { perror("prctl"); return 1; }
    }
    if (getcwd(g_proc_cwd, sizeof(g_proc_cwd)) == NULL) g_proc_cwd[0] = '\0';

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

    pthread_t th[16];
    WfWorker ws[16];
    memset(ws, 0, sizeof(ws));
    for (int i = 0; i < workers; i += 1)
    {
        ws[i].id = i;
        ws[i].cpu = cpus[i % ncpus];
        ws[i].lfd = lfd;
        if (pthread_create(&th[i], NULL, worker_main, &ws[i]) != 0) { perror("pthread_create"); return 1; }
    }

    if (ready_file != NULL)
    {
        FILE* f = fopen(ready_file, "w");
        if (f != NULL) { fprintf(f, "ready %d\n", (int)getpid()); fclose(f); }
    }

    for (int i = 0; i < workers; i += 1) pthread_join(th[i], NULL);

    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    uint64_t total_reqs = 0, total_statx = 0;
    for (int i = 0; i < workers; i += 1) { total_reqs += ws[i].req_count; total_statx += ws[i].statx_calls; }
    if (stats_file != NULL)
    {
        FILE* f = fopen(stats_file, "w");
        if (f != NULL)
        {
            fprintf(f, "workers=%d\treqs=%llu\tstatx_calls=%llu\tmaxrss_kb=%ld\tminflt=%ld\tmajflt=%ld\n",
                    workers, (unsigned long long)total_reqs, (unsigned long long)total_statx,
                    ru.ru_maxrss, ru.ru_minflt, ru.ru_majflt);
            fclose(f);
        }
    }
    if (sock[0] != '@') unlink(sock);
    return 0;
}
