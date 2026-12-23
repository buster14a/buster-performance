#include <immintrin.h>
#define T __attribute__((target("avx2")))
T void one(__m256i* r, const __m256i* a, const __m256i* b) { *r = _mm256_xor_si256(*a, *b); }
T int find(const unsigned char* p, const unsigned char* q, long n) { for (long i = 0; i < n; i += 32) { if (_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i*)(p + i)), _mm256_loadu_si256((const __m256i*)(q + i)))) != -1) return (int)i; } return -1; }
