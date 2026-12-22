#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
static int n;
pid_t fork(void)
{
    pid_t (*real)(void) = (pid_t(*)(void))dlsym(RTLD_NEXT, "fork");
    n += 1;
    if (n == atoi(getenv("FAIL_FORK"))) { errno = EAGAIN; return -1; }
    return real();
}
__attribute__((constructor)) static void once(void) { unsetenv("LD_PRELOAD"); }
