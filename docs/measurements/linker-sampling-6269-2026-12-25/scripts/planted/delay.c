// Delays of a daemon that another process can change between requests: behind accept, and in front of the first send of an answer.
#include <fcntl.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
static volatile unsigned long* delay_words;
static int delay_due;
__attribute__((constructor)) static void delay_map(void)
{
    const char* const path = getenv("ABSORB_WORDS");
    const int file = path != NULL ? open(path, O_RDONLY | O_CLOEXEC) : -1;
    if (file >= 0)
    {
        void* const words = mmap(NULL, 4096, PROT_READ, MAP_SHARED | MAP_POPULATE, file, 0);
        delay_words = words != MAP_FAILED ? words : NULL;
        close(file);
    }
}
static unsigned long delay_now(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (unsigned long)now.tv_sec * 1000000000ul + (unsigned long)now.tv_nsec;
}
static void delay_wait(unsigned int which)
{
    const unsigned long until = delay_words != NULL && delay_words[which] != 0 ? delay_now() + delay_words[which] : 0;
    while (until != 0 && delay_now() < until)
    {
    }
}
int __real_accept(int fd, struct sockaddr* address, socklen_t* length);
int __wrap_accept(int fd, struct sockaddr* address, socklen_t* length)
{
    const int result = __real_accept(fd, address, length);
    delay_due = 1;
    delay_wait(0);
    return result;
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
