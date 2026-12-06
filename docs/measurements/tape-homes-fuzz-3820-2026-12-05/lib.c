// lib.c: helpers every build of a seed links, compiled once by clang -O2.
//
// They are the other side of the calling convention for the code under test:
//
// - lib_guard fills rbx, rbp and r12 to r15 with known values, calls a
//   generated function and returns a mask of the callee-saved registers that
//   came back changed (0 when the callee and everything it called preserved
//   them). Homes push and pop these registers; a pop missing on one return
//   shows here even where no caller of the buggy function held a home.
// - lib_rsp_mod16 returns its caller's stack pointer, at the call, modulo 16:
//   0 when the caller kept the ABI's alignment, which an odd count of homes'
//   pushes must not break.
// - lib_drive calls a generated callback with eight arguments (two on the
//   stack), keeping its own state in callee-saved registers across the calls
//   as clang -O2 does, and passing int arguments computed in 64-bit registers,
//   whose upper halves the ABI leaves unspecified.
// - lib_set_* write through a pointer from code the compiler under test did
//   not build.
// - lib_pin_* return their argument: gen --pin-offsets routes addresses at a
//   constant nonzero offset through them (see gen.c's pin).

typedef long Callback8(int, unsigned, long, long*, int, unsigned, long, int);

__asm__(".text\n"
        ".globl lib_guard\n"
        ".type lib_guard,@function\n"
        "lib_guard:\n"
        "    pushq %rbp\n"
        "    pushq %rbx\n"
        "    pushq %r12\n"
        "    pushq %r13\n"
        "    pushq %r14\n"
        "    pushq %r15\n"
        "    pushq %rdx\n"
        "    movq %rdi, %rax\n"
        "    movq %rsi, %rdi\n"
        "    movabsq $0x5a5a5a5a10000001, %rbx\n"
        "    movabsq $0x5a5a5a5a20000002, %r12\n"
        "    movabsq $0x5a5a5a5a30000003, %r13\n"
        "    movabsq $0x5a5a5a5a40000004, %r14\n"
        "    movabsq $0x5a5a5a5a50000005, %r15\n"
        "    movabsq $0x5a5a5a5a60000006, %rbp\n"
        "    callq *%rax\n"
        "    xorl %r8d, %r8d\n"
        "    movabsq $0x5a5a5a5a10000001, %rdx\n"
        "    cmpq %rdx, %rbx\n"
        "    setne %cl\n"
        "    movzbl %cl, %ecx\n"
        "    orq %rcx, %r8\n"
        "    movabsq $0x5a5a5a5a20000002, %rdx\n"
        "    cmpq %rdx, %r12\n"
        "    setne %cl\n"
        "    movzbl %cl, %ecx\n"
        "    shlq $1, %rcx\n"
        "    orq %rcx, %r8\n"
        "    movabsq $0x5a5a5a5a30000003, %rdx\n"
        "    cmpq %rdx, %r13\n"
        "    setne %cl\n"
        "    movzbl %cl, %ecx\n"
        "    shlq $2, %rcx\n"
        "    orq %rcx, %r8\n"
        "    movabsq $0x5a5a5a5a40000004, %rdx\n"
        "    cmpq %rdx, %r14\n"
        "    setne %cl\n"
        "    movzbl %cl, %ecx\n"
        "    shlq $3, %rcx\n"
        "    orq %rcx, %r8\n"
        "    movabsq $0x5a5a5a5a50000005, %rdx\n"
        "    cmpq %rdx, %r15\n"
        "    setne %cl\n"
        "    movzbl %cl, %ecx\n"
        "    shlq $4, %rcx\n"
        "    orq %rcx, %r8\n"
        "    movabsq $0x5a5a5a5a60000006, %rdx\n"
        "    cmpq %rdx, %rbp\n"
        "    setne %cl\n"
        "    movzbl %cl, %ecx\n"
        "    shlq $5, %rcx\n"
        "    orq %rcx, %r8\n"
        "    popq %rdx\n"
        "    movq %rax, (%rdx)\n"
        "    movq %r8, %rax\n"
        "    popq %r15\n"
        "    popq %r14\n"
        "    popq %r13\n"
        "    popq %r12\n"
        "    popq %rbx\n"
        "    popq %rbp\n"
        "    retq\n"
        ".size lib_guard, .-lib_guard\n"
        ".globl lib_rsp_mod16\n"
        ".type lib_rsp_mod16,@function\n"
        "lib_rsp_mod16:\n"
        "    leaq 8(%rsp), %rax\n"
        "    andl $15, %eax\n"
        "    retq\n"
        ".size lib_rsp_mod16, .-lib_rsp_mod16\n");

long lib_drive(Callback8* callback, long seed, int count)
{
    // The cells stay within the generator's bound for a long (2^41): a callback reads them through its pointer.
    long cells[4] = { seed, seed ^ 0x5555, seed / 2, 7 };
    unsigned long acc = (unsigned long)seed * 0x9E3779B97F4A7C15UL;
    unsigned long k1 = acc ^ 0xabcdefUL;
    unsigned long k2 = acc >> 7;
    for (int i = 0; i < count; i += 1)
    {
        long r = callback((int)(acc >> 13), (unsigned)(acc * 5u), (long)(k1 ^ (unsigned long)i), &cells[i & 3],
                          (int)(k2 + acc), (unsigned)(k1 >> 3), (long)(acc + k2), (int)(acc * k1));
        acc = acc * 6364136223846793005UL + (unsigned long)r + k1;
        k1 += (unsigned long)r ^ k2;
        k2 = k2 * 31u + (unsigned long)i;
    }
    return (long)(acc ^ k1 ^ k2 ^ (unsigned long)cells[0] ^ (unsigned long)cells[1] ^ (unsigned long)cells[2] ^
                  (unsigned long)cells[3]);
}

void lib_set_long(long* p, long v)
{
    *p = v;
}

void lib_set_int(int* p, int v)
{
    *p = v;
}

void lib_set_uint(unsigned* p, unsigned v)
{
    *p = v;
}

long* lib_pin_long(long* p)
{
    return p;
}

int* lib_pin_int(int* p)
{
    return p;
}

unsigned* lib_pin_uint(unsigned* p)
{
    return p;
}
