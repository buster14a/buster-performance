// What Mod 3's rules for os.h rest on (README.md): errno and errors in both of its forms, what ASan sees in each, and three failures that
// the kernel itself gives. Built and run by probes.sh, with buster's src/ on the include path.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>
#include <buster/base.h>
#include <buster/os.h>

#define PROBE_BYTES (1u << 18)

static int probe_in;
static size_t probe_got;
static uint8_t probe_seen[PROBE_BYTES];
static uint8_t probe_bytes[PROBE_BYTES];

static void probe_tick(int signal_number)
{
    (void)signal_number;
}

static void* probe_reader(void* argument)
{
    sigset_t all;
    sigfillset(&all);
    pthread_sigmask(SIG_BLOCK, &all, NULL);
    ssize_t got = 1;
    while (got > 0)
    {
        usleep(700);
        got = read(probe_in, probe_seen + probe_got, 3000);
        probe_got += got > 0 ? (size_t)got : 0u;
    }
    return argument;
}

int main(int argc, char** argv)
{
    const char* const form = BUSTER_WF_LIBC_SYSCALLS ? "the C library's form" : "the kernel's form";
    if (argc > 1 && strcmp(argv[1], "overflow") == 0)
    {
        char small[16];
        const int file = wf_sys_open2("/proc/self/exe", O_RDONLY);
        const long got = wf_sys_read_raw(file, small, (size_t)(16 * argc));
        printf("%s: read %ld bytes into 16, and nobody said a word\n", form, got);
    }
    else if (argc > 1 && strcmp(argv[1], "errors") == 0)
    {
        errno = EBUSY;
        const long read_result = wf_sys_read_raw(-1, NULL, 0);
        const int read_errno = errno;
        errno = EBUSY;
        const long map_result = wf_sys_call6(SYS_mmap, 0, 0, PROT_READ, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
        printf("%s: a bad read gives %ld and leaves errno %s, a bad mapping gives %ld (MAP_FAILED is %ld)\n", form, read_result, read_errno == EBUSY ? "as it was" : "changed", map_result, (long)MAP_FAILED);
    }
    else
    {
        int ends[2];
        bool good = pipe(ends) == 0;
        probe_in = ends[0];
        fcntl(ends[1], F_SETPIPE_SZ, 4096);
        for (size_t i = 0u; i < PROBE_BYTES; i += 1u)
        {
            probe_bytes[i] = (uint8_t)(i * 31u + (i >> 9u));
        }
        sigaction(SIGALRM, &(struct sigaction){ .sa_handler = probe_tick }, NULL);
        pthread_t thread;
        pthread_create(&thread, NULL, probe_reader, NULL);
        setitimer(ITIMER_REAL, &(struct itimerval){ { 0, 300 }, { 0, 300 } }, NULL);
        size_t done = 0u;
        bool interrupted = false;
        bool brief = false;
        while (good && done < PROBE_BYTES)
        {
            const struct iovec piece = { probe_bytes + done, PROBE_BYTES - done };
            const long wrote = wf_sys_writev_raw(ends[1], &piece, 1);
            interrupted = interrupted || wrote == -EINTR;
            brief = brief || (wrote > 0 && (size_t)wrote < PROBE_BYTES - done);
            good = wrote > 0 || wrote == -EINTR;
            done += wrote > 0 ? (size_t)wrote : 0u;
        }
        setitimer(ITIMER_REAL, &(struct itimerval){ 0 }, NULL);
        close(ends[1]);
        pthread_join(thread, NULL);
        good = good && probe_got == PROBE_BYTES && memcmp(probe_seen, probe_bytes, PROBE_BYTES) == 0;
        signal(SIGXFSZ, SIG_IGN);
        setrlimit(RLIMIT_FSIZE, &(struct rlimit){ 10000, RLIM_INFINITY });
        char path[] = "/tmp/probe-XXXXXX";
        const int file = mkstemp(path);
        const long first = wf_sys_call6(SYS_pwrite64, file, (long)probe_bytes, 16384, 0, 0, 0);
        const long second = wf_sys_call6(SYS_pwrite64, file, (long)(probe_bytes + 10000), 6384, 10000, 0, 0);
        unlink(path);
        const int system_file = open("/sys/kernel/mm/transparent_hugepage/enabled", O_RDONLY);
        const long mapping = wf_sys_call6(SYS_mmap, 0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE, system_file, 0);
        printf("%s: writes interrupted %s, writes cut short %s, all bytes arrive %s, at the file's limit %ld and then %ld, mapping a file of /sys %ld\n", form, interrupted ? "yes" : "no", brief ? "yes" : "no", good ? "yes" : "no", first, second, mapping);
    }
    return 0;
}
