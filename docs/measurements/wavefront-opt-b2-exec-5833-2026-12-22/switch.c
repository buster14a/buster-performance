long pick(long w, long n, long *q)
{
    long a = q[0], b = q[1], c = q[2], d = q[3], e = q[4], f = q[5], g = q[6], h = q[7];
    long j = q[8], k = q[9], l = q[10], m = q[11], o = q[12], r = q[13], s = q[14], t = q[15];
    for (; n > 0; n--)
    {
        a += b; b ^= c; c += d; d ^= e; e += f; f ^= g; g += h; h ^= j;
        j += k; k ^= l; l += m; m ^= o; o += r; r ^= s; s += t; t ^= a;
    }
    switch (w)
    {
        case 1: a += 5; break;
        case 2: b -= 7; break;
        case 3: c *= 3; break;
        case 4: d ^= 9; break;
        case 5: e += 11; break;
    }
    return a + 3 * b + 5 * c + 7 * d + 9 * e + 11 * f + 13 * g + 15 * h + 17 * j + 19 * k + 21 * l + 23 * m + 25 * o + 27 * r + 29 * s + 31 * t;
}
int main(void)
{
    long q[16];
    for (int i = 0; i < 16; i++) q[i] = i * 3 + 1;
    return (int)(pick(3, 3, q) & 127);
}
