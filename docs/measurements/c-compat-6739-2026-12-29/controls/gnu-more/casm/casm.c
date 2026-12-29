#if BUSTER_CASE == 1
int main(void)
{
    unsigned x = 37u, y = 5u;
    unsigned want = x + y;
    __asm__("addl %1, %0" : "+r"(x) : "r"(y) : "cc");
    return x != want;
}
#elif BUSTER_CASE == 2
int main(void)
{
    unsigned x = 0xffffffffu;
    unsigned want = x + 1u;
    __asm__("addl $1, %0" : "+r"(x) : : "cc");
    return x != want;
}
#elif BUSTER_CASE == 3
int main(void)
{
    unsigned x = 0x80000001u;
    unsigned want = x + 0u;
    __asm__("addl $0, %[dst]" : [dst] "+r"(x) : : "cc");
    return x != want;
}
#elif BUSTER_CASE == 4
int main(void)
{
    unsigned x = 0xfffffffbu, y = 9u, out;
    unsigned want = x + y;
    __asm__("addl %2, %0" : "=r"(out) : "0"(x), "r"(y) : "cc");
    return out != want;
}
#elif BUSTER_CASE == 5
int main(void)
{
    unsigned long x = 0x100000000UL, y = 0x23456789UL;
    unsigned long want = x + y;
    __asm__("addq %1, %0" : "+r"(x) : "r"(y) : "cc");
    return x != want;
}
#elif BUSTER_CASE == 6
int main(void)
{
    unsigned long x = 0x7fffffffffffffffUL;
    unsigned long want = x + 1UL;
    __asm__("addq $1, %0" : "+r"(x) : : "cc");
    return x != want;
}
#elif BUSTER_CASE == 7
int main(void)
{
    unsigned long x = 0xaaaaaaaaaaaaaaaaUL;
    unsigned long want = x + 0UL;
    __asm__("addq $0, %0" : "+r"(x) : : "cc");
    return x != want;
}
#elif BUSTER_CASE == 8
int main(void)
{
    unsigned long x = 0xfffffffffffffff0UL, y = 0x20UL, out;
    unsigned long want = x + y;
    __asm__("addq %[y], %[out]" : [out] "=r"(out) : "0"(x), [y] "r"(y) : "cc");
    return out != want;
}
#elif BUSTER_CASE == 9
int main(void)
{
    unsigned x = 1000u, y = 999u;
    unsigned want = x - y;
    __asm__("subl %1, %0" : "+r"(x) : "r"(y) : "cc");
    return x != want;
}
#elif BUSTER_CASE == 10
int main(void)
{
    unsigned x = 0xffffffffu;
    unsigned want = x - 0x80000000u;
    __asm__("subl $0x80000000, %0" : "+r"(x) : : "cc");
    return x != want;
}
#elif BUSTER_CASE == 11
int main(void)
{
    unsigned x = 0x89abcdefu;
    unsigned want = x - 0u;
    __asm__("subl $0, %[dst]" : [dst] "+r"(x) : : "cc");
    return x != want;
}
#elif BUSTER_CASE == 12
int main(void)
{
    unsigned x = 0u, y = 1u, out;
    unsigned want = x - y;
    __asm__("subl %2, %0" : "=r"(out) : "0"(x), "r"(y) : "cc");
    return out != want;
}
#elif BUSTER_CASE == 13
int main(void)
{
    unsigned long x = 0x123456789abcdef0UL, y = 0x100000000UL;
    unsigned long want = x - y;
    __asm__("subq %[sub], %[acc]" : [acc] "+r"(x) : [sub] "r"(y) : "cc");
    return x != want;
}
#elif BUSTER_CASE == 14
int main(void)
{
    unsigned long x = 0UL;
    unsigned long want = x - 1UL;
    __asm__("subq $1, %0" : "+r"(x) : : "cc");
    return x != want;
}
#elif BUSTER_CASE == 15
int main(void)
{
    unsigned long x = 0x8000000000000001UL;
    unsigned long want = x - 0UL;
    __asm__("subq $0, %[acc]" : [acc] "+r"(x) : : "cc");
    return x != want;
}
#elif BUSTER_CASE == 16
int main(void)
{
    unsigned long x = 0UL, y = 0x100000000UL, out;
    unsigned long want = x - y;
    __asm__("subq %[y], %[out]" : [out] "=r"(out) : "0"(x), [y] "r"(y) : "cc");
    return out != want;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
