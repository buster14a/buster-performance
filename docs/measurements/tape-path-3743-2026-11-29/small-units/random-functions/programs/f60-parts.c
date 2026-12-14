int printf(const char*, ...);
struct S { long a; int b; char c; double d; };
struct B { unsigned lo : 3; int mid : 7; unsigned wide : 20; unsigned hi : 5; signed char tail : 4; };
long f60(long x, long y)
{
    short h = (short)(x * 7);
    struct S s = { x, (int)y, (char)x, 1.5 };
    struct B bf = { (unsigned)x, (int)y, (unsigned)x * 5u, (unsigned)y, (signed char)x };
    __int128 big = (__int128)x * y;
    long m = bf.hi % ((s.c & 7) + 1);
    long t = (long)(big * 3 + big);
    long c = ((((long)(big * 3 + big)) >> (h & 31)) & 15);
    long e0 = ((int)((unsigned)(bf.hi % ((s.c & 7) + 1)) << ((((long)(big * 3 + big)) >> (h & 31)) & 15)));
    long e0b = ((int)((unsigned)m << c));
    long e0c = ((int)((unsigned)(bf.hi % ((s.c & 7) + 1)) << c));
    long e0d = ((int)((unsigned)m << ((((long)(big * 3 + big)) >> (h & 31)) & 15)));
    long e0e = ((int)((unsigned)(bf.hi % 2) << ((t >> (h & 31)) & 15)));
    long e0f = ((int)((unsigned)(y % ((s.c & 7) + 1)) << ((((long)(big * 3 + big)) >> (h & 31)) & 15)));
    long e0g = ((int)((unsigned)(bf.hi % ((s.c & 7) + 1)) << ((((long)(big + big)) >> (h & 31)) & 15)));
    long e0h = ((int)((unsigned)(bf.hi % ((s.c & 7) + 1)) << (((long)(big * 3)) & 15)));
    long e0i = (long)(bf.hi % ((s.c & 7) + 1)) + (long)(big * 3);
    printf("m=%ld t=%ld c=%ld e0=%ld e0b=%ld e0c=%ld e0d=%ld e0e=%ld e0f=%ld e0g=%ld e0h=%ld e0i=%ld\n", m, t, c, e0, e0b, e0c, e0d, e0e, e0f, e0g, e0h, e0i);
    return 0;
}
int main(void) { f60(1, 3); return 0; }
