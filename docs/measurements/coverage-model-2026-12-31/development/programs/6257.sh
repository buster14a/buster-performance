# issue: 6257
# on: cc
# what: returning a 3-byte structure from a pointer loads 8 bytes and faults at a protected page end
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

struct Rgb { unsigned char r, g, b; };
__attribute__((noinline)) struct Rgb get(const struct Rgb* p) { return *p; }

int main(void)
{
    long page = sysconf(_SC_PAGESIZE);
    unsigned char* m = mmap(0, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    mprotect(m + page, page, PROT_NONE);
    memset(m, 'x', page);
    struct Rgb last = get((const struct Rgb*)(m + page) - 1);
    printf("%c%c%c\n", last.r, last.g, last.b);
    return 0;
}
E
same a.c
