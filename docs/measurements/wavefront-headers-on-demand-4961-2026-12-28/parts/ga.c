#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <x86intrin.h>
static uint64_t tab[4096]; static uint32_t idx[4096]; static volatile long long sink;
static double now(void){struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec*1e9+t.tv_nsec;}
#define F __attribute__((noinline)) static __m512i
F qq(int n){ __m512i s=_mm512_setzero_si512(); for(int i=0;i<n;i++){ s=_mm512_xor_si512(s,_mm512_mask_i32gather_epi64(s,0xff,_mm256_loadu_si256((void*)(idx+(i*8&4095))),tab,8)); } return s; }
F qq2(int n){ __m512i s=_mm512_setzero_si512(); for(int i=0;i<n;i++){ s=_mm512_xor_si512(s,_mm512_mask_i32gather_epi64(s,0x3,_mm256_loadu_si256((void*)(idx+(i*8&4095))),tab,8)); } return s; }
F dd8(int n){ __m256i s=_mm256_setzero_si256(); for(int i=0;i<n;i++){ s=_mm256_xor_si256(s,_mm256_i32gather_epi32((int*)tab,_mm256_loadu_si256((void*)(idx+(i*8&4095))),8)); } return _mm512_castsi256_si512(s); }
F dd16(int n){ __m512i s=_mm512_setzero_si512(); for(int i=0;i<n;i++){ s=_mm512_xor_si512(s,_mm512_i32gather_epi32(_mm512_loadu_si512(idx+(i*16&4095)),tab,8)); } return s; }
F sc8(int n){ __m512i s=_mm512_setzero_si512(); for(int i=0;i<n;i++){ const uint32_t* x=idx+(i*8&4095); __m128i a=_mm_loadl_epi64((void*)(tab+x[0])),b=_mm_loadl_epi64((void*)(tab+x[2])),c=_mm_loadl_epi64((void*)(tab+x[4])),d=_mm_loadl_epi64((void*)(tab+x[6]));
 a=_mm_castpd_si128(_mm_loadh_pd(_mm_castsi128_pd(a),(double*)(tab+x[1]))); b=_mm_castpd_si128(_mm_loadh_pd(_mm_castsi128_pd(b),(double*)(tab+x[3]))); c=_mm_castpd_si128(_mm_loadh_pd(_mm_castsi128_pd(c),(double*)(tab+x[5]))); d=_mm_castpd_si128(_mm_loadh_pd(_mm_castsi128_pd(d),(double*)(tab+x[7])));
 s=_mm512_xor_si512(s,_mm512_inserti64x4(_mm512_castsi256_si512(_mm256_set_m128i(b,a)),_mm256_set_m128i(d,c),1)); } return s; }
int main(void){ for(int i=0;i<4096;i++){ tab[i]=i*0x9e3779b97f4a7c15ull; idx[i]=(i*2654435761u)>>20; }
 struct { const char* n; __m512i (*f)(int); } t[]={{"gather qq, 8 lanes",qq},{"gather qq, 2 of 8 lanes",qq2},{"gather dd, 8 lanes",dd8},{"gather dd, 16 lanes",dd16},{"8 scalar loads of 8 bytes",sc8}};
 for(unsigned k=0;k<5;k++){ double b=1e18; for(int q=0;q<7;q++){ double x=now(); sink+=_mm_cvtsi128_si64(_mm512_castsi512_si128(t[k].f(1000000))); x=now()-x; if(x<b)b=x; } printf("%s: %.2f ns\n",t[k].n,b/1e6);} }
