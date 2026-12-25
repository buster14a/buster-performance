// Delays that another process can change between links and between relinks: behind a link's main, and in a daemon in front of the first
// send of an answer. The time right before one is written down, with a delay or without.
#include <fcntl.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
static volatile unsigned long* delay_words; // how long a link waits, how long a daemon does, and when each began to
static int delay_due;
__attribute__((constructor)) static void delay_map(void)
{
    const char* const path = getenv("ARRIVE_WORDS");
    const int file = path != NULL ? open(path, O_RDWR | O_CLOEXEC) : -1;
    if (file >= 0)
    {
        void* const words = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_POPULATE, file, 0);
        delay_words = words != MAP_FAILED ? words : NULL;
        close(file);
    }
}
static unsigned long delay_now(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC_RAW, &now);
    return (unsigned long)now.tv_sec * 1000000000ul + (unsigned long)now.tv_nsec;
}
static void delay_wait(unsigned int which)
{
    if (delay_words != NULL)
    {
        const unsigned long begin = delay_now();
        delay_words[2 + which] = begin;
        while (delay_now() < begin + delay_words[which])
        {
        }
    }
}
__attribute__((destructor)) static void delay_end(void)
{
    delay_wait(0);
}
int __real_accept(int fd, struct sockaddr* address, socklen_t* length);
int __wrap_accept(int fd, struct sockaddr* address, socklen_t* length)
{
    delay_due = 1;
    return __real_accept(fd, address, length);
}
ssize_t __real_send(int fd, const void* bytes, size_t length, int flags);
ssize_t __wrap_send(int fd, const void* bytes, size_t length, int flags)
{
    if (delay_due)
    {
        delay_due = 0;
        delay_wait(1);
    }
    return __real_send(fd, bytes, length, flags);
}
