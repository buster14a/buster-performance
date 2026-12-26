// darwin_CC_SHA256 without the CPU's SHA instructions, which valgrind 3.22 doesn't know. For counting only.
#include <stdint.h>
#include <string.h>
static uint32_t k[64];
static uint32_t ror(uint32_t x, int n) { return x >> n | x << (32 - n); }
static void constants(void)
{
    // The first 32 bits of the fractional parts of the cube roots of the first 64 primes.
    int n = 0;
    for (int p = 2; n < 64; p += 1)
    {
        int prime = 1;
        for (int d = 2; d * d <= p; d += 1) { prime &= p % d != 0; }
        if (prime)
        {
            unsigned __int128 want = (unsigned __int128)p << 96, low = 0, high = (unsigned __int128)8 << 32;
            while (high - low > 1) { unsigned __int128 m = (low + high) / 2; if (m * m * m <= want) { low = m; } else { high = m; } }
            k[n++] = (uint32_t)low;
        }
    }
}
void* darwin_CC_SHA256(const void* data, int length, void* digest)
{
    if (!k[0]) { constants(); }
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    static uint8_t text[8192];
    uint32_t n = (uint32_t)length, whole = (n + 9 + 63) / 64 * 64;
    memset(text, 0, whole);
    memcpy(text, data, n);
    text[n] = 0x80;
    uint64_t bits = __builtin_bswap64((uint64_t)n * 8);
    memcpy(text + whole - 8, &bits, 8);
    for (uint32_t at = 0; at < whole; at += 64)
    {
        uint32_t w[64], s[8];
        memcpy(w, text + at, 64);
        for (int i = 0; i < 16; i += 1) { w[i] = __builtin_bswap32(w[i]); }
        for (int i = 16; i < 64; i += 1)
        {
            w[i] = w[i - 16] + (ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ w[i - 2] >> 10);
        }
        memcpy(s, h, 32);
        for (int i = 0; i < 64; i += 1)
        {
            uint32_t a = s[7] + (ror(s[4], 6) ^ ror(s[4], 11) ^ ror(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + k[i] + w[i];
            uint32_t b = (ror(s[0], 2) ^ ror(s[0], 13) ^ ror(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
            memmove(s + 1, s, 28);
            s[4] += a;
            s[0] = a + b;
        }
        for (int i = 0; i < 8; i += 1) { h[i] += s[i]; }
    }
    for (int i = 0; i < 8; i += 1) { h[i] = __builtin_bswap32(h[i]); }
    memcpy(digest, h, 32);
    return digest;
}
