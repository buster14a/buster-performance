// A tile of a matrix product with 36 sums of 16 floats: more live vectors than there are registers. build.sh compiles it with LLVM's basic
// allocator, which spills a value for its whole life as K-RA does, and move_spills.py puts the slots SHIFT bytes past a multiple of 64.
#include <immintrin.h>
#include <stddef.h>
#define ROWS 12
#define ACROSS(X, r) X(r, 0) X(r, 1) X(r, 2)
#define EACH(X) ACROSS(X, 0) ACROSS(X, 1) ACROSS(X, 2) ACROSS(X, 3) ACROSS(X, 4) ACROSS(X, 5) ACROSS(X, 6) ACROSS(X, 7) ACROSS(X, 8) ACROSS(X, 9) ACROSS(X, 10) ACROSS(X, 11)
#define SUM(r, c) __m512 s##r##_##c = _mm512_setzero_ps();
#define STEP(r, c) s##r##_##c = _mm512_fmadd_ps(_mm512_set1_ps(a[r]), b##c, s##r##_##c);
#define STORE(r, c) _mm512_storeu_ps(out + 48 * r + 16 * c, s##r##_##c);
void TILE(float* restrict out, const float* restrict a, const float* restrict b, size_t n)
{
    EACH(SUM)
    for (size_t k = 0; k < n; k += 1)
    {
        const __m512 b0 = _mm512_loadu_ps(b);
        const __m512 b1 = _mm512_loadu_ps(b + 16);
        const __m512 b2 = _mm512_loadu_ps(b + 32);
        EACH(STEP)
        a += ROWS;
        b += 48;
    }
    EACH(STORE)
}
