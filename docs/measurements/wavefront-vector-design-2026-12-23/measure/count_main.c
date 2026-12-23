#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
// The counters' page is a file's, so that they outlive a process that ends by _exit.
struct { uint64_t n[2]; char rest[4080]; } spill_page __attribute__((aligned(4096)));
extern uint64_t spill_counts[2] __attribute__((alias("spill_page")));
uint64_t spill_save;
__attribute__((constructor)) static void share(void)
{
    const int fd = open(getenv("SPILL_COUNTS"), O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (fd < 0 || ftruncate(fd, 4096) != 0 || mmap(&spill_page, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0) == MAP_FAILED) { _exit(99); }
}
