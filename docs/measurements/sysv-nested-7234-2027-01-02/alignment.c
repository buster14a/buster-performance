// Check the actual hidden result pointer passed by a compiled caller.
// Build the peer with Clang -DPEER, and the caller with -DCHECK_UNION or -DCHECK_STRUCT.
#include <stddef.h>

typedef long Wide __attribute__((vector_size(WIDTH)));
typedef struct { double head; } __attribute__((aligned(WIDTH))) Partial;
typedef union
{
    Wide vector;
    Partial smaller[1];
} Overlay;

typedef struct
{
    _Alignas(WIDTH) long value[WIDTH / 4];
} Larger;

#ifdef CHECK_UNION
typedef Overlay T;
#define ELEM vector
#else
typedef Larger T;
#define ELEM value
#endif

typedef T (*Producer)(long);
T write_value(long seed);
int run(long seed, Producer indirect, long n);

#ifdef PEER
#include <stdio.h>
#include <stdint.h>
static unsigned bad_alignment;
static unsigned visits;
void inspect(long* p, long seed)
{
    bad_alignment += ((uintptr_t)p & (WIDTH - 1)) != 0;
    ++visits;
    for (size_t i = 0; i < sizeof(T)/sizeof(long); ++i)
    {
        p[i] = seed + (long)(i * 13);
    }
}

// Read the incoming %rdi before the callee can make any local copy.
// Pass it to inspect, then return the same pointer in %rax.
__asm__(".text\n"
        ".globl write_value\n"
        ".type write_value,@function\n"
        "write_value:\n"
        "pushq %rdi\n"
        "call inspect\n"
        "popq %rax\n"
        "ret\n"
        ".size write_value,.-write_value\n");

// The caller starts at all four legal 16-byte boundaries in a cache line.
extern int at_depth(long seed, Producer indirect, long n, long delta);
__asm__(".text\n"
        ".globl at_depth\n"
        ".type at_depth,@function\n"
        "at_depth:\n"
        "pushq %rbp\n"
        "movq %rsp,%rbp\n"
        "andq $-64,%rsp\n"
        "subq %rcx,%rsp\n"
        "call run\n"
        "leave\n"
        "ret\n"
        ".size at_depth,.-at_depth\n");

int main(void)
{
    int bad = 0;
    for (int i = 0; i < 8; ++i)
    {
        bad += at_depth(101 + i, write_value, 101 + i * 19, (i & 3) * 16);
    }
    printf("width=%u bytes=%zu calls=%u misaligned=%u wrong=%d\n", WIDTH, sizeof(T), visits, bad_alignment, bad);
    return bad_alignment || bad || visits != 24;
}
#else

int run(long seed, Producer indirect, long n)
{
    volatile long keep[3] = { seed + 2, seed + 5, seed + 42 };
#ifdef VLA
    volatile char buffer[n];
    buffer[0] = 3;
    buffer[n - 1] = 9;
#else
    (void)n;
#endif
    T a = write_value(seed);
    T b = indirect(seed + 500);
    write_value(seed + 1000);
    int bad = 0;
    for (size_t i = 0; i < sizeof(T)/sizeof(long); ++i)
    {
        bad |= a.ELEM[i] != seed + (long)(13*i);
        bad |= b.ELEM[i] != seed + 500 + (long)(13*i);
    }
    bad |= keep[0] != seed + 2 || keep[1] != seed + 5 || keep[2] != seed + 42;
#ifdef VLA
    bad |= buffer[0] != 3 || buffer[n - 1] != 9;
#endif
    return bad;
}
#endif
