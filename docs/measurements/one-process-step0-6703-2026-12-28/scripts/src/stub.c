// stub.c: stands for a compiler that takes no time. Called as "stub ... -MF DEP -c SOURCE -o OBJECT", it copies the object
// and the depfile that buster-cc wrote for the same names, from the directory that STUB_REF names at build time.
// "stub --all LIST [FIRST STEP]" copies every pair of LIST, for what the copying alone takes. No C library.
#include <fcntl.h>
#include <stdint.h>
#include <sys/syscall.h>
static long sys(long n, long a, long b, long c, long d) { long r; register long r10 __asm__("r10") = d; __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10) : "rcx", "r11", "memory"); return r; }
static char buf[1 << 20];
static void end(int code) { for (;;) sys(SYS_exit_group, code, 0, 0, 0); }
static int same(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static char* add(char* at, const char* s) { while (*s) *at++ = *s++; *at = 0; return at; }
static void copy(const char* to, const char* suffix, const char* stem)
{
    char from[4096]; add(add(add(from, STUB_REF "/"), stem), suffix);
    long in = sys(SYS_openat, AT_FDCWD, (long)from, O_RDONLY, 0); if (in < 0) end(4);
    long n = sys(SYS_read, in, (long)buf, sizeof buf, 0); if (n < 0 || n == (long)sizeof buf) end(5);
    sys(SYS_close, in, 0, 0, 0);
    long out = sys(SYS_openat, AT_FDCWD, (long)to, O_WRONLY | O_CREAT | O_TRUNC, 0666); if (out < 0) end(6);
    if (sys(SYS_write, out, (long)buf, n, 0) != n) end(7);
    sys(SYS_close, out, 0, 0, 0);
}
__attribute__((used)) static void start(long* sp)
{
    long argc = sp[0]; char** argv = (char**)(sp + 1); const char* obj = 0; const char* dep = 0;
    if (argc > 2 && same(argv[1], "--all"))
    {
        static char list[1 << 20]; long fd = sys(SYS_openat, AT_FDCWD, (long)argv[2], O_RDONLY, 0); long n = sys(SYS_read, fd, (long)list, sizeof list - 1, 0);
        long first = argc > 4 ? argv[3][0] - '0' : 0, step = argc > 4 ? argv[4][0] - '0' : 1, line = 0;
        for (long i = 0; i < n;) { char* o = list + i; while (list[i] != '\n') i++; list[i++] = 0; if (line++ % step == first) { char d[4096]; add(add(d, o), ".d"); copy(d, ".d", o); copy(o, "", o); } }
        end(0);
    }
    for (long i = 1; i + 1 < argc; i++) { if (same(argv[i], "-o")) obj = argv[++i]; else if (same(argv[i], "-MF")) dep = argv[++i]; }
    if (!obj || !dep) end(3);
    copy(dep, ".d", obj); copy(obj, "", obj); end(0);
}
__attribute__((naked, noreturn)) void _start(void) { __asm__("mov %rsp, %rdi\nand $-16, %rsp\ncall start\n"); }
