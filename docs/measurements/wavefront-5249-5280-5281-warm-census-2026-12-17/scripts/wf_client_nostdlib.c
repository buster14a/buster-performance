#include "wf_wire.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define WF_STACK_WIRE 4096u
#define WF_MAX_CWD 1024u

static bool wf_starts_with(const char* s, const char* prefix)
{
    size_t i = 0;
    while (prefix[i] != 0 && s[i] == prefix[i])
    {
        i += 1;
    }
    return prefix[i] == 0;
}

#if defined(WF_CLIENT_LIBC) && WF_CLIENT_LIBC

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <unistd.h>

static size_t wfc_strlen(const char* s) { return strlen(s); }
static void wfc_copy(void* d, const void* s, size_t n) { if (n) memcpy(d, s, n); }
static int wfc_memfd_create(void) { return (int)syscall(SYS_memfd_create, "wf", 1u); }

static int wfc_connect(const char* sock)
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
        if (n + 1 >= sizeof(addr.sun_path)) { close(fd); return -1; }
        addr.sun_path[0] = '\0';
        memcpy(addr.sun_path + 1, sock + 1, n);
        alen = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + n);
    }
    else
    {
        size_t n = strlen(sock);
        if (n >= sizeof(addr.sun_path)) { close(fd); return -1; }
        memcpy(addr.sun_path, sock, n + 1);
        alen = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + n + 1);
    }
    int rc;
    do { rc = connect(fd, (const struct sockaddr*)&addr, alen); } while (rc < 0 && errno == EINTR);
    if (rc != 0) { close(fd); return -1; }
    return fd;
}

static bool wfc_send_all(int fd, const void* buf, size_t len, int attach_fd)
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

static bool wfc_read_all(int fd, void* buf, size_t len)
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

static void wfc_write_stderr(const void* buf, size_t len)
{
    const uint8_t* p = (const uint8_t*)buf;
    size_t off = 0;
    while (off < len)
    {
        ssize_t n = write(2, p + off, len - off);
        if (n > 0) off += (size_t)n;
        else if (n < 0 && errno == EINTR) continue;
        else break;
    }
}

static uint8_t* wfc_alloc(size_t sz, uint8_t* sbuf)
{
    return sz <= WF_STACK_WIRE ? sbuf : (uint8_t*)malloc(sz);
}
static void wfc_free(uint8_t* p, size_t sz, uint8_t* sbuf)
{
    (void)sz;
    if (p != NULL && p != sbuf) free(p);
}
static const char* wfc_getcwd(char* buf, size_t sz)
{
    const char* r = getcwd(buf, sz);
    return r ? r : ".";
}
static void wfc_close(int fd) { close(fd); }

#else

#include <sys/syscall.h>

#define WFC_AF_UNIX 1
#define WFC_SOCK_STREAM 1
#define WFC_SOCK_CLOEXEC 0x80000
#define WFC_MSG_NOSIGNAL 0x4000
#define WFC_SOL_SOCKET 1
#define WFC_SCM_RIGHTS 1
#define WFC_EINTR 4
#define WFC_PROT_RW 3
#define WFC_MAP_PRIV_ANON 0x22

struct wfc_sockaddr_un
{
    uint16_t sun_family;
    char sun_path[108];
};

struct wfc_iovec
{
    void* iov_base;
    size_t iov_len;
};

struct wfc_cmsghdr
{
    size_t cmsg_len;
    int cmsg_level;
    int cmsg_type;
};

struct wfc_msghdr
{
    void* msg_name;
    uint32_t msg_namelen;
    uint32_t pad0;
    struct wfc_iovec* msg_iov;
    size_t msg_iovlen;
    void* msg_control;
    size_t msg_controllen;
    int msg_flags;
    int pad1;
};

static inline long sys1(long n, long a1)
{
    long ret;
    __asm__ volatile("syscall" : "=a"(ret) : "a"(n), "D"(a1) : "rcx", "r11", "memory");
    return ret;
}
static inline long sys2(long n, long a1, long a2)
{
    long ret;
    __asm__ volatile("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2) : "rcx", "r11", "memory");
    return ret;
}
static inline long sys3(long n, long a1, long a2, long a3)
{
    long ret;
    __asm__ volatile("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "rcx", "r11", "memory");
    return ret;
}
static inline long sys6(long n, long a1, long a2, long a3, long a4, long a5, long a6)
{
    long ret;
    register long r10 __asm__("r10") = a4;
    register long r8 __asm__("r8") = a5;
    register long r9 __asm__("r9") = a6;
    __asm__ volatile("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
    return ret;
}

void* memcpy(void* dst, const void* src, size_t n);
void* memset(void* dst, int c, size_t n);
void _start(void);

void* memcpy(void* dst, const void* src, size_t n)
{
    void* d = dst;
    const void* s = src;
    size_t cnt = n;
    __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(cnt) : : "memory");
    return dst;
}
void* memset(void* dst, int c, size_t n)
{
    void* d = dst;
    size_t cnt = n;
    __asm__ volatile("rep stosb" : "+D"(d), "+c"(cnt) : "a"((unsigned char)c) : "memory");
    return dst;
}

static size_t wfc_strlen(const char* s)
{
    size_t n = 0;
    while (s[n] != 0) n += 1;
    return n;
}
static void wfc_copy(void* d, const void* s, size_t n)
{
    if (n != 0) memcpy(d, s, n);
}
static int wfc_memfd_create(void)
{
    return (int)sys2(SYS_memfd_create, (long)"wf", 1L);
}
static void wfc_close(int fd)
{
    sys1(SYS_close, fd);
}

static int wfc_connect(const char* sock)
{
    int fd = (int)sys3(SYS_socket, WFC_AF_UNIX, WFC_SOCK_STREAM | WFC_SOCK_CLOEXEC, 0);
    if (fd < 0) return -1;
    struct wfc_sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = WFC_AF_UNIX;
    long alen = 0;
    if (sock[0] == '@')
    {
        size_t n = wfc_strlen(sock + 1);
        if (n + 1 >= sizeof(addr.sun_path)) { wfc_close(fd); return -1; }
        addr.sun_path[0] = '\0';
        wfc_copy(addr.sun_path + 1, sock + 1, n);
        alen = (long)(2u + 1u + n);
    }
    else
    {
        size_t n = wfc_strlen(sock);
        if (n >= sizeof(addr.sun_path)) { wfc_close(fd); return -1; }
        wfc_copy(addr.sun_path, sock, n + 1);
        alen = (long)(2u + n + 1u);
    }
    long rc;
    do { rc = sys3(SYS_connect, fd, (long)&addr, alen); } while (rc == -WFC_EINTR);
    if (rc != 0) { wfc_close(fd); return -1; }
    return fd;
}

static bool wfc_send_all(int fd, const void* buf, size_t len, int attach_fd)
{
    const uint8_t* p = (const uint8_t*)buf;
    size_t off = 0;
    while (off < len)
    {
        long n;
        if (off == 0 && attach_fd >= 0)
        {
            struct wfc_iovec iov = { .iov_base = (void*)p, .iov_len = len };
            uint64_t cbuf[4] = { 0 };
            struct wfc_cmsghdr* cm = (struct wfc_cmsghdr*)cbuf;
            cm->cmsg_len = sizeof(struct wfc_cmsghdr) + sizeof(int);
            cm->cmsg_level = WFC_SOL_SOCKET;
            cm->cmsg_type = WFC_SCM_RIGHTS;
            *(int*)((uint8_t*)cbuf + sizeof(struct wfc_cmsghdr)) = attach_fd;
            struct wfc_msghdr msg;
            memset(&msg, 0, sizeof(msg));
            msg.msg_iov = &iov;
            msg.msg_iovlen = 1;
            msg.msg_control = cbuf;
            msg.msg_controllen = 24u;
            n = sys3(SYS_sendmsg, fd, (long)&msg, WFC_MSG_NOSIGNAL);
        }
        else
        {
            n = sys6(SYS_sendto, fd, (long)(p + off), (long)(len - off), WFC_MSG_NOSIGNAL, 0, 0);
        }
        if (n > 0) off += (size_t)n;
        else if (n == -WFC_EINTR) continue;
        else return false;
    }
    return true;
}

static bool wfc_read_all(int fd, void* buf, size_t len)
{
    uint8_t* p = (uint8_t*)buf;
    size_t off = 0;
    while (off < len)
    {
        long n = sys3(SYS_read, fd, (long)(p + off), (long)(len - off));
        if (n > 0) off += (size_t)n;
        else if (n == -WFC_EINTR) continue;
        else return false;
    }
    return true;
}

static void wfc_write_stderr(const void* buf, size_t len)
{
    const uint8_t* p = (const uint8_t*)buf;
    size_t off = 0;
    while (off < len)
    {
        long n = sys3(SYS_write, 2, (long)(p + off), (long)(len - off));
        if (n > 0) off += (size_t)n;
        else if (n == -WFC_EINTR) continue;
        else break;
    }
}

static uint8_t* wfc_alloc(size_t sz, uint8_t* sbuf)
{
    if (sz <= WF_STACK_WIRE) return sbuf;
    long a = sys6(SYS_mmap, 0, (long)sz, WFC_PROT_RW, WFC_MAP_PRIV_ANON, -1, 0);
    return (unsigned long)a > (unsigned long)-4096L ? (uint8_t*)0 : (uint8_t*)a;
}

static void wfc_free(uint8_t* p, size_t sz, uint8_t* sbuf)
{
    if (p != (uint8_t*)0 && p != sbuf) sys2(SYS_munmap, (long)p, (long)sz);
}

static const char* wfc_getcwd(char* buf, size_t sz)
{
    long r = sys2(SYS_getcwd, (long)buf, (long)sz);
    return r > 0 ? buf : ".";
}

#endif

static int wfc_run(int argc, char** argv, char** envp)
{
    const char* sock = (const char*)0;
    bool use_memfd = false;
    bool statx_val = false;
    for (int i = 0; envp != (char**)0 && envp[i] != (char*)0; i += 1)
    {
        if (wf_starts_with(envp[i], "WF_SOCK=")) sock = envp[i] + 8;
        else if (wf_starts_with(envp[i], "WF_MEMFD=1")) use_memfd = true;
        else if (wf_starts_with(envp[i], "WF_STATX=1")) statx_val = true;
    }
    if (sock == (const char*)0 || sock[0] == 0)
    {
        static const char msg[] = "wf-client: WF_SOCK unset\n";
        wfc_write_stderr(msg, sizeof(msg) - 1);
        return 2;
    }

    int fd = wfc_connect(sock);
    if (fd < 0)
    {
        static const char msg[] = "wf-client: connect failed\n";
        wfc_write_stderr(msg, sizeof(msg) - 1);
        return 3;
    }

    char cwd_buf[WF_MAX_CWD];
    const char* cwd = wfc_getcwd(cwd_buf, sizeof(cwd_buf));
    size_t cwd_len = wfc_strlen(cwd);
    uint32_t send_argc = argc > 1 ? (uint32_t)(argc - 1) : 0u;
    size_t payload = 4u + cwd_len + 1u;
    for (uint32_t i = 0; i < send_argc; i += 1)
    {
        payload += 4u + wfc_strlen(argv[1 + i]) + 1u;
    }
    size_t total = sizeof(WfWireReq) + payload;

    uint8_t stack_buf[WF_STACK_WIRE];
    uint8_t* wire = wfc_alloc(total, stack_buf);
    if (wire == (uint8_t*)0)
    {
        wfc_close(fd);
        return 4;
    }

    int mfd = -1;
    uint32_t flags = statx_val ? WF_FLAG_STATX_VAL : 0u;
    if (use_memfd)
    {
        mfd = wfc_memfd_create();
        if (mfd >= 0) flags |= WF_FLAG_HAS_MEMFD;
    }

    WfWireReq req = {
        .magic = WF_WIRE_MAGIC,
        .kind = WF_REQ_COMPILE,
        .flags = flags,
        .argc = send_argc,
        .payload_bytes = (uint32_t)payload,
        .reserved = 0u,
    };
    wfc_copy(wire, &req, sizeof(req));
    size_t cur = sizeof(req);
    uint32_t cl32 = (uint32_t)cwd_len;
    wfc_copy(wire + cur, &cl32, 4u); cur += 4u;
    wfc_copy(wire + cur, cwd, cwd_len + 1u); cur += cwd_len + 1u;
    for (uint32_t i = 0; i < send_argc; i += 1)
    {
        size_t al = wfc_strlen(argv[1 + i]);
        uint32_t al32 = (uint32_t)al;
        wfc_copy(wire + cur, &al32, 4u); cur += 4u;
        wfc_copy(wire + cur, argv[1 + i], al + 1u); cur += al + 1u;
    }

    bool ok = wfc_send_all(fd, wire, total, mfd);
    if (mfd >= 0) wfc_close(mfd);
    wfc_free(wire, total, stack_buf);

    int exit_code = 5;
    if (ok)
    {
        WfWireResp resp;
        if (wfc_read_all(fd, &resp, sizeof(resp)) && resp.magic == WF_WIRE_MAGIC)
        {
            if (resp.stderr_bytes != 0u && resp.stderr_bytes <= WF_WIRE_MAX_PAYLOAD)
            {
                uint8_t* ebuf = wfc_alloc(resp.stderr_bytes, stack_buf);
                if (ebuf != (uint8_t*)0 && wfc_read_all(fd, ebuf, resp.stderr_bytes))
                {
                    wfc_write_stderr(ebuf, resp.stderr_bytes);
                }
                wfc_free(ebuf, resp.stderr_bytes, stack_buf);
            }
            exit_code = resp.exit_code;
        }
    }
    wfc_close(fd);
    return exit_code;
}

#if defined(WF_CLIENT_LIBC) && WF_CLIENT_LIBC
int main(int argc, char** argv, char** envp)
{
    return wfc_run(argc, argv, envp);
}
#else
static void wfc_entry(uintptr_t* sp)
{
    int argc = (int)sp[0];
    char** argv = (char**)(sp + 1);
    char** envp = argv + argc + 1;
    int rc = wfc_run(argc, argv, envp);
    sys1(SYS_exit_group, rc);
    __builtin_unreachable();
}

__attribute__((naked)) void _start(void)
{
    __asm__ volatile(
        "xor %%rbp, %%rbp\n\t"
        "mov %%rsp, %%rdi\n\t"
        "and $-16, %%rsp\n\t"
        "call %P0\n\t"
        "ud2\n\t"
        : : "i"(wfc_entry) : "memory");
}
#endif
