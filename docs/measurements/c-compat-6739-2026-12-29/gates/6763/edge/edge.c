/* C23 type inference. 1..10 are programs. 11..18 translate only. */
#if BUSTER_CASE == 1
typedef unsigned char byte;
int main(void)
{
    byte original = 253;
    auto b = original;
    return !_Generic(&b, byte *: 1, default: 0) || b != 253;
}
#elif BUSTER_CASE == 2
static auto wide = 0x100000001L;
int main(void)
{
    static const auto other = 0x100000001L;
    return !_Generic(&other, const long *: 1, default: 0) || other != wide;
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile int v = 7;
    const auto x = v;
    return !_Generic(&x, const int *: 1, default: 0) || x != 7;
}
#elif BUSTER_CASE == 4
int main(void)
{
    typedef unsigned long alias;
    { auto alias = 5L; return !_Generic(&alias, long *: 1, default: 0) || alias != 5; }
}
#elif BUSTER_CASE == 5
int main(void)
{
    auto ((p)) = 3.25;
    return !_Generic(p, double: 1, default: 0) || p != 3.25;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int two[2] = { 6, 8 };
    const auto p = two;
    return !_Generic(&p, int *const *: 1, default: 0) || p[1] != 8;
}
#elif BUSTER_CASE == 7
int main(void)
{
    auto unsigned long n = 0;
    auto int a, b;
    a = 1;
    b = 2;
    return sizeof n != sizeof(long) || n + a + b != 3;
}
#elif BUSTER_CASE == 8
int main(void)
{
    int n = 0;
    auto x = (++n, 7ul);
    return n != 1 || !_Generic(&x, unsigned long *: 1, default: 0) || x != 7;
}
#elif BUSTER_CASE == 9
int main(void)
{
    struct Pair { short a; long b; };
    auto t = (struct Pair){ 5, 7 };
    return !_Generic(t, struct Pair: 1, default: 0) || t.a != 5 || t.b != 7;
}
#elif BUSTER_CASE == 10
int main(void)
{
    auto a = 1L;
    auto b = &a;
    auto c = &b;
    ++**c;
    return !_Generic(&c, long ***: 1, default: 0) || a != 2;
}
#elif BUSTER_CASE == 11
void invalid(void) { auto n; }
#elif BUSTER_CASE == 12
void invalid(void) { auto n = { 3L }; }
#elif BUSTER_CASE == 13
void invalid(void) { auto n = 1, m = 2; }
#elif BUSTER_CASE == 14
void invalid(void) { auto *p = (int *)0; }
#elif BUSTER_CASE == 15
void invalid(void) { auto n = n; }
#elif BUSTER_CASE == 16
void invalid(void) { auto n = (void)0; }
#elif BUSTER_CASE == 17
void invalid(void) { const auto n = 7L; n = 8; }
#elif BUSTER_CASE == 18
void invalid(void) { typedef auto n = 1; }
#else
#error missing BUSTER_CASE
#endif
