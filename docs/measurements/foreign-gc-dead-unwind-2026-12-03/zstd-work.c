typedef __SIZE_TYPE__ size_t;
extern size_t ZSTD_decompress(void *, size_t, const void *, size_t);
extern const unsigned char sample[300];
static unsigned char plain[16966];
int check(void)
{
    size_t n = ZSTD_decompress(plain, sizeof(plain), sample, sizeof(sample));
    if (n != sizeof(plain)) return 1;
    unsigned h = 2166136261u;
    for (size_t i=0; i<n; ++i) h=(h^plain[i])*16777619u;
    return h == 1871589908u ? 37 : 2;
}
