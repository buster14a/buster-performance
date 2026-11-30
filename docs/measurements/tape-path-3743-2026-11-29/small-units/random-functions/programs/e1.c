/* Fixed registers evicted in a row (a 128-bit multiplication's rax and rdx, a record copy's rdi, rsi and rcx, a
   clear's rdi, rcx and rax): a value moved out of one must not go into one evicted a moment before, which the
   operation then overwrites. */
struct Big { long a; long pad[30]; long z; };
static long h5(long a, long b, long c, long d, long e) { return a + b * 3 + c * 5 + d * 7 + e * 11; }
static long h6(long a, long b, long c, long d, long e, long f) { return a + b * 3 + c * 5 + d * 7 + e * 11 + f * 13; }
static long h7(long a, long b, long c, long d, long e, long f, long g) { return a + b * 3 + c * 5 + d * 7 + e * 11 + f * 13 + g * 17; }
long run(long x)
{
    long y = x * 3 + 1;
    long d = y + 4;
    __int128 big = (__int128)x * y;
    unsigned __int128 ubig = (unsigned __int128)(unsigned long)x * 5u;
    struct Big one = { x, { 1, 2, 3 }, y };
    struct Big two = { y, { 4, 5, 6 }, x };
    struct Big three;
    struct Big* pt = &three;
    struct Big* pu = &two;
    __int128 other = big + 7;
    __int128* pa = &big;
    __int128* pb = &other;
    /* Each shape is an initializer of its own, so that what waits in registers is its own operands alone. */
    /* A remainder waiting in rdx, with rax free. */
    const long m1 = (x % d) + (long)(big * 3);
    const long m2 = (x % d) + (long)((__int128)x * y);
    const long m3 = (x % d) + (long)(ubig * ubig);
    const long m4 = (x % d) + (long)(big * big);
    /* A 128-bit operand's address in rdx with every register held: the eviction spills it, and its reload must
       not take rdx back. */
    const long m5 = h6(x + 1, x + 2, x + 3, x + 4, x + 5, (long)(*pa * *pb));
    /* A clear of more than 128 bytes with four values waiting in registers, and with six. */
    const long m6 = h5(x + 1, x + 2, x + 3, x + 4, ((struct Big){ .a = y }).a);
    const long m7 = (x + 1) + ((x + 2) * ((x + 3) + ((x + 4) * ((struct Big){ .z = y }).z)));
    const long m8 = h7(x + 1, x + 2, x + 3, x + 4, x + 5, x + 6, ((struct Big){ .a = y }).a);
    /* A record copy of more than 64 bytes with six and seven values waiting, and one whose target's address is in
       rcx with every other register held. */
    const long m9 = h7(x + 1, x + 2, x + 3, x + 4, x + 5, x + 6, (three = two).z);
    const long m10 = (x + 1) + ((x + 2) * ((x + 3) + ((x + 4) * ((x + 5) + ((x + 6) * (three = one).a)))));
    const long m11 = (x + 1) + ((x + 2) * ((x + 3) + ((x + 4) * ((x + 5) + ((x + 6) * ((x + 7) + (three = two).a))))));
    const long m12 = h5(x + 1, x + 2, x + 3, x + 4, (*pt = *pu).z);
    const long all[12] = { m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12 };
    unsigned long h = 0;
    for (int i = 0; i < 12; i++)
    {
        h = h * 31 + (unsigned long)all[i];
    }
    return (long)(h >> 1);
}
