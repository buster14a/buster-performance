#if BUSTER_CASE == 1
unsigned f(unsigned a, unsigned b)
{
    __asm__("addl %1, %0" : "+r"(a) : "r"(b) : "cc");
    return a;
}
#elif BUSTER_CASE == 2
unsigned long f(unsigned long base, unsigned long index)
{
    unsigned long result;
    __asm__("leaq 24(%[base],%[index],8), %[result]"
            : [result] "=r"(result)
            : [base] "r"(base), [index] "r"(index));
    return result;
}
#elif BUSTER_CASE == 3
unsigned f(unsigned a, unsigned b)
{
    unsigned out;
    __asm__("movl %1, %0; subl %2, %0"
            : "=&r"(out) : "r"(a), "r"(b) : "cc");
    return out;
}
#else
#error "define BUSTER_CASE as 1, 2 or 3"
#endif

int main(void)
{
#if BUSTER_CASE == 1
    return f(0xfffffff0u, 32u) != 16u;
#elif BUSTER_CASE == 2
    return f(65536ul, 32ul) != 65816ul;
#else
    return f(5u, 7u) != 0xfffffffeu;
#endif
}
