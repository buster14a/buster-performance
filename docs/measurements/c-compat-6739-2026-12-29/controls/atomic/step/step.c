// Distinguish a two-element step from a two-byte step on x86-64.
#include <stdatomic.h>
#include <stdint.h>

#if BUSTER_CASE == 1
#define ADVANCE(x) atomic_fetch_add((x), 2)
#define START 1
#define SIGN 1
#elif BUSTER_CASE == 2
#define ADVANCE(x) atomic_fetch_add_explicit((x), 2, memory_order_relaxed)
#define START 1
#define SIGN 1
#elif BUSTER_CASE == 3
#define ADVANCE(x) atomic_fetch_sub((x), 2)
#define START 5
#define SIGN -1
#elif BUSTER_CASE == 4
#define ADVANCE(x) atomic_fetch_sub_explicit((x), 2, memory_order_relaxed)
#define START 5
#define SIGN -1
#else
#error "define BUSTER_CASE from 1 through 4"
#endif

int main(void)
{
    int storage[8];
    _Atomic(int *) pointer = &storage[START];
    int *old = ADVANCE(&pointer);
    uintptr_t begin = (uintptr_t)&storage[START];
    uintptr_t end = (uintptr_t)atomic_load(&pointer);
    uintptr_t step = SIGN == 1 ? end - begin : begin - end;
    int status = 1;
    if (old == &storage[START])
    {
        status = step == 2 * sizeof(int) ? 0 : step == 2 ? 2 : 3;
    }
    return status;
}
