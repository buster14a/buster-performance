#include <cstdint>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#define __device__
#define __host__
#define __noinline__
#define __forceinline__ inline
enum { TF_FLOAT32 = 1 << 3, TF_LDOUBLE = 1 << 4 };
__host__ inline bool is_digit_ch(unsigned char c) { return c >= 48 && c <= 57; }
inline bool is_xdigit_ch(unsigned char c) { return (c >= 48 && c <= 57) || (c >= 97 && c <= 102) || (c >= 65 && c <= 70); }
__device__ __noinline__ void parse_float_token(
    const char* s, uint32_t len, bool is_hex, uint64_t& out_val, uint16_t& out_flags)
{
    uint16_t fl = 0;
    uint32_t end = len;
    if (end > 0 && (s[end-1] == 'f' || s[end-1] == 'F')) { fl |= TF_FLOAT32; end--; }
    else if (end > 0 && (s[end-1] == 'l' || s[end-1] == 'L')) { fl |= TF_LDOUBLE; end--; }

    double dv = 0.0;
    if (is_hex) {
        uint32_t i = 2;
        double mant = 0.0;
        while (i < end && is_xdigit_ch((unsigned char)s[i])) {
            char c = s[i++];
            int d = (c >= '0' && c <= '9') ? (c - '0') :
                    (c >= 'a' && c <= 'f') ? (c - 'a' + 10) : (c - 'A' + 10);
            mant = mant * 16.0 + d;
        }
        if (i < end && s[i] == '.') {
            i++;
            double frac = 1.0 / 16.0;
            while (i < end && is_xdigit_ch((unsigned char)s[i])) {
                char c = s[i++];
                int d = (c >= '0' && c <= '9') ? (c - '0') :
                        (c >= 'a' && c <= 'f') ? (c - 'a' + 10) : (c - 'A' + 10);
                mant += d * frac;
                frac /= 16.0;
            }
        }
        int exp2 = 0;
        if (i < end && (s[i] == 'p' || s[i] == 'P')) {
            i++;
            int sign = 1;
            if (i < end && (s[i] == '+' || s[i] == '-')) { if (s[i] == '-') sign = -1; i++; }
            while (i < end && is_digit_ch((unsigned char)s[i])) exp2 = exp2 * 10 + (s[i++] - '0');
            exp2 *= sign;
        }
        dv = ldexp(mant, exp2);
    } else {
        uint32_t i = 0;
        double mant = 0.0;
        int exp10 = 0;
        int sig_digits = 0;
        while (i < end && is_digit_ch((unsigned char)s[i])) {
            if (sig_digits < 19) {
                mant = mant * 10.0 + (s[i] - '0');
                if (mant > 0.0) sig_digits++;
            } else {
                exp10++;
            }
            i++;
        }
        if (i < end && s[i] == '.') {
            i++;
            while (i < end && is_digit_ch((unsigned char)s[i])) {
                if (sig_digits < 19) {
                    mant = mant * 10.0 + (s[i] - '0');
                    if (mant > 0.0) sig_digits++;
                    exp10--;
                }
                i++;
            }
        }
        if (i < end && (s[i] == 'e' || s[i] == 'E')) {
            i++;
            int sign = 1;
            if (i < end && (s[i] == '+' || s[i] == '-')) { if (s[i] == '-') sign = -1; i++; }
            int e = 0;
            while (i < end && is_digit_ch((unsigned char)s[i])) {
                if (e < 10000) e = e * 10 + (s[i] - '0');
                i++;
            }
            exp10 += sign * e;
        }
        if (exp10 != 0 && mant != 0.0) {
            dv = mant * pow(10.0, (double)exp10);
        } else {
            dv = mant;
        }
    }
    uint64_t bits = 0;
    memcpy(&bits, &dv, sizeof(double));
    out_val = bits;
    out_flags = fl;
}
int main() { char l[512]; long n = 0, bad = 0, f = 0, fbad = 0, worst = 0;
  while (fgets(l, sizeof l, stdin)) { l[strcspn(l, "\n")] = 0; uint64_t v; uint16_t fl; uint32_t len = strlen(l); bool hex = len > 1 && (l[1] == 'x' || l[1] == 'X');
    parse_float_token(l, len, hex, v, fl); double g; memcpy(&g, &v, 8);
    if (fl & TF_FLOAT32) { ++f; float a = (float)g, b = strtof(l, 0); if (memcmp(&a, &b, 4)) { ++fbad; } }
    else if (!(fl & TF_LDOUBLE)) { ++n; double r = strtod(l, 0); int64_t x, y; memcpy(&x, &g, 8); memcpy(&y, &r, 8); if (x != y) { ++bad; long d = labs(x - y); if (d > worst) worst = d; if (bad <= 4) printf("  %s -> %.17g, right is %.17g\n", l, g, r); } } }
  printf("double: %ld of %ld constants differ from strtod, worst %ld ULP; float: %ld of %ld\n", bad, n, worst, fbad, f); }
