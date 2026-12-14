typedef struct { long a; struct { int x, y; } p[4]; unsigned long long dr[8]; } U;
static const char* name_of(void) { return __func__; }
static long pretty(void) { const char* p = __FUNCTION__; return p[0] + p[5]; }
__attribute__((section(".rodata"))) static long writable = 3;
long run(long x)
{
    long r = 0;
    for (int n = 0; n < 4; n += 1)
    {
        r += (long)__builtin_offsetof(U, dr[n]) + (long)__builtin_offsetof(U, p[n].y) * 3;
    }
    const char* bytes = "xyz";
    char tmp[sizeof(((U*)0)->p[0]) + sizeof(((const char*)bytes)[0])];
    int* ints = (int[]){ 1, 2, 3 };
    char tmp2[sizeof((ints + 1)[0])];
    writable += x;
    __asm__ __volatile__("" : : : "memory");
    long k = x;
    __asm__("" : "+r"(k));
    return r * 1000 + name_of()[0] + pretty() + (long)sizeof(tmp) * 7 + (long)sizeof(tmp2) * 11 + writable + k;
}
