void store(long *p, long i, long v, long n, long *q)
{
    long a = q[0], b = q[1], c = q[2], d = q[3], e = q[4], f = q[5], g = q[6], h = q[7];
    long j = q[8], k = q[9], l = q[10], m = q[11], o = q[12], r = q[13], s = q[14], t = q[15];
    for (; n > 0; n--)
    {
        a += b; b ^= c; c += d; d ^= e; e += f; f ^= g; g += h; h ^= j;
        j += k; k ^= l; l += m; m ^= o; o += r; r ^= s; s += t; t ^= a;
    }
    p[i] = v;
    q[0] = a; q[1] = b; q[2] = c; q[3] = d; q[4] = e; q[5] = f; q[6] = g; q[7] = h;
    q[8] = j; q[9] = k; q[10] = l; q[11] = m; q[12] = o; q[13] = r; q[14] = s; q[15] = t;
}
int main(void)
{
    long q[16], p[4] = { 0 }, sum = 0;
    for (int i = 0; i < 16; i++) q[i] = i * 3 + 1;
    store(p, 2, 77, 3, q);
    for (int i = 0; i < 16; i++) sum = sum * 31 + q[i];
    return (int)((sum ^ p[2]) & 127);
}
