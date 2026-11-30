int printf(const char*, ...);
struct Big { long a; long pad[30]; long z; };   /* 256 bytes */
static long h5(long a, long b, long c, long d, long e) { return a + b * 3 + c * 5 + d * 7 + e * 11; }
static long h7(long a, long b, long c, long d, long e, long f, long g) { return a + b * 3 + c * 5 + d * 7 + e * 11 + f * 13 + g * 17; }
long f(long x, long y)
{
    struct Big one = { x, { 1, 2, 3 }, y };
    struct Big two = { y, { 4, 5, 6 }, x };
    struct Big three;
    /* (C) zeroing more than 128 bytes with four values waiting in registers */
    long r1 = h5(x + 1, x + 2, x + 3, x + 4, ((struct Big){ .a = y }).a);
    long r2 = (x + 1) + ((x + 2) * ((x + 3) + ((x + 4) * ((struct Big){ .z = y }).z)));
    /* (B) a record copy of more than 64 bytes with six values waiting */
    long r3 = h7(x + 1, x + 2, x + 3, x + 4, x + 5, x + 6, (three = two).z);
    long r4 = (x + 1) + ((x + 2) * ((x + 3) + ((x + 4) * ((x + 5) + ((x + 6) * (three = one).a)))));
    long r5 = (x + 1) + ((x + 2) * ((x + 3) + ((x + 4) * ((x + 5) + ((x + 6) * ((x + 7) + (three = two).a))))));
    printf("%ld %ld %ld %ld %ld\n", r1, r2, r3, r4, r5);
    return 0;
}
int main(void) { f(100, 3); f(-77, 12); return 0; }
