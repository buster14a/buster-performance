int printf(const char*, ...);
long f(long x, long y)
{
    __int128 big = (__int128)x * y;
    unsigned __int128 ubig = (unsigned __int128)(unsigned long)x * 5u;
    long d = y + 4;
    long r1 = (x % d) + (long)(big * 3);
    long r2 = (x / d) + (long)(big * 3);
    long r3 = (x * 5) + (long)(big * 3);
    long r4 = (x % d) + (long)(big + big);
    long r5 = (x % d) + (long)((__int128)x * y);
    long r6 = (x * 5) + (long)((__int128)x * y);
    long r7 = (x % d) + (long)(big >> 3);
    long r8 = (x % d) + (long)(ubig << 5);
    long r9 = (x % d) * (y % d) + (x % 3) * (y / 3) + (long)(big * 7);
    long r10 = (x % d) + (long)(ubig * ubig);
    long r11 = (x % d) + (long)(big * big);
    long r12 = ((x + 1) * (y + 2)) + ((x + 3) * ((y + 4) * ((x + 5) * ((long)(big * 3) + (x % d)))));
    printf("%ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld\n", r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12);
    return 0;
}
int main(void) { f(100, 3); f(-77, 12); return 0; }
