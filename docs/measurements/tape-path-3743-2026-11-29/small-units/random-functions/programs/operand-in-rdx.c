static long h6(long a, long b, long c, long d, long e, long f) { return a + b * 3 + c * 5 + d * 7 + e * 11 + f * 13; }
long run(long x)
{
    long y = x * 3 + 1;
    __int128 big = (__int128)x * y;
    __int128 other = big + 7;
    __int128* pa = &big;
    __int128* pb = &other;
    return h6(x + 1, x + 2, x + 3, x + 4, x + 5, (long)(*pa * *pb));
}
