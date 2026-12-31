# issue: 6259
# on: O2
# what: __atomic_compare_exchange_n writes *expected after a success
. "$LIB"
cat > a.c <<'E'
#define _GNU_SOURCE
#include <sys/mman.h>
__attribute__((noinline)) static int hand_over(long* t, long* expected)
{
    return __atomic_compare_exchange_n(t, expected, 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}
int main(void)
{
    long* p = (long*)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) return 2;
    *p = 0;
    long t = 0;
    if (mprotect(p, 4096, PROT_READ)) return 3;
    return hand_over(&t, p) && t == 1 ? 0 : 1;
}
E
LIBS=-latomic same a.c
