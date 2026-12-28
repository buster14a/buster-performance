#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <x86intrin.h>
static uint32_t off[4097]; static uint32_t ids[4096]; static uint16_t masks[256];
static double now(void){struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec*1e9+t.tv_nsec;}
__attribute__((noinline)) static void scat(int n){ for(int i=0;i<n;i++){ __m512i id=_mm512_loadu_si512(ids+(i*16&4095)); __m512i o=_mm512_set1_epi32(i); _mm512_mask_i32scatter_epi32(off,masks[i&255],id,o,4);} }
__attribute__((noinline)) static void comp(int n){ const __m512i d=_mm512_set1_epi32(4096); for(int i=0;i<n;i++){ __m512i id=_mm512_loadu_si512(ids+(i*16&4095)); __m512i o=_mm512_set1_epi32(i); __mmask16 k=masks[i&255];
 __m512i l=_mm512_mask_compress_epi32(d,k,id), f=_mm512_maskz_compress_epi32(k,o); __m128i l4=_mm512_castsi512_si128(l), f4=_mm512_castsi512_si128(f);
 uint64_t a=_mm_cvtsi128_si64(l4), b=_mm_extract_epi64(l4,1), x=_mm_cvtsi128_si64(f4), y=_mm_extract_epi64(f4,1);
 off[(uint32_t)a]=x; off[a>>32]=x>>32; off[(uint32_t)b]=y; off[b>>32]=y>>32; if(__builtin_expect(_mm_popcnt_u32(k)>4,0)){ uint32_t u[16],v[16]; _mm512_storeu_si512(u,l); _mm512_storeu_si512(v,f); for(int j=4;j<_mm_popcnt_u32(k);j++) off[u[j]]=v[j]; } } }
int main(void){ for(int i=0;i<4096;i++) ids[i]=(i*2654435761u)>>20; for (int m=0;m<4;m++){ for(int i=0;i<256;i++){ uint32_t r=(i*2654435761u)>>8; masks[i]= m==0?0: m==1? 1u<<(r&15) : m==2? (1u<<(r&15))|(1u<<(r>>4&15))|(1u<<(r>>8&15)) : 0xffff; }
 for(int k=0;k<2;k++){ double b=1e18; for(int q=0;q<7;q++){ double t=now(); (k?comp:scat)(1000000); t=now()-t; if(t<b)b=t; } printf("%s masks %d: %.2f ns a vector\n",k?"stores":"scatter",m,b/1e6);} } }
