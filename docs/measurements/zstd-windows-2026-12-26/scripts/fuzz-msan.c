// Differential: libzstd's frames of many shapes and levels, then changed ones; exact-size heap buffers so ASan sees any stray byte.
#define ZSTD_STATIC_LINKING_ONLY
#include <zstd.h>
#include <zstd_errors.h>
#include <immintrin.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sanitizer/msan_interface.h>
#include <buster/base.h>
#include <buster/compiler/zstd_decompress.c>
static uint64_t st; static uint32_t rnd(void){st^=st<<13;st^=st>>7;st^=st<<17;return (uint32_t)(st>>16);}
int main(int c,char**v){st=strtoull(v[1],0,0)*0x9E3779B97F4A7C15ull|1;double lim=atof(v[2]);time_t t0=time(0);
 unsigned long good=0,mut=0,both=0,weok=0,refok=0,differ=0,n4=0;ZSTD_CCtx*cc=ZSTD_createCCtx();ZSTD_DCtx*dc=ZSTD_createDCtx();
 while(difftime(time(0),t0)<lim){
  size_t n=rnd()%8==0?rnd()%400000:rnd()%4==0?rnd()%30000:rnd()%600;uint8_t*in=malloc(n+1);uint32_t alpha=1+rnd()%(rnd()%2?255:9),shape=rnd()%6;
  for(size_t i=0;i<n;){uint32_t k=rnd()%(shape==0?1:12);if(i>4&&k<(shape==1?11u:5u)){size_t off=1+rnd()%(rnd()%2?(i<40?i:40):i),len=3+rnd()%(rnd()%16==0?5000:rnd()%2?12:70);if(off>i)off=i;while(len--&&i<n){in[i]=in[i-off];i++;}}else{uint32_t len=1+rnd()%(rnd()%16==0?900:14);while(len--&&i<n)in[i++]=(uint8_t)(shape==2?(rnd()%alpha)*(rnd()%alpha)/alpha:rnd()%alpha);}}
  size_t cap=ZSTD_compressBound(n);uint8_t*z=malloc(cap);ZSTD_CCtx_reset(cc,ZSTD_reset_session_and_parameters);
  static const int lv[]={-50,-5,-1,1,2,3,5,7,9,12,16,19};ZSTD_CCtx_setParameter(cc,ZSTD_c_compressionLevel,lv[rnd()%(n>50000?9:12)]);ZSTD_CCtx_setParameter(cc,ZSTD_c_checksumFlag,rnd()%3==0);ZSTD_CCtx_setParameter(cc,ZSTD_c_contentSizeFlag,rnd()%4!=0);
  if(rnd()%4==0)ZSTD_CCtx_setParameter(cc,ZSTD_c_literalCompressionMode,rnd()%3);if(rnd()%6==0)ZSTD_CCtx_setParameter(cc,ZSTD_c_targetCBlockSize,1340+rnd()%5000);
  size_t m=ZSTD_compress2(cc,z,cap,in,n);if(!ZSTD_isError(m))__msan_unpoison(z,m);if(ZSTD_isError(m))return 9;
  uint8_t*x=malloc(m);memcpy(x,z,m);uint8_t*o=malloc(n?n:1);ZstdError e=zstd_decompress(x,m,o,n);if(!e)__msan_check_mem_is_initialized(o,n);good++;
  if(e||memcmp(o,in,n)){printf("WRONG valid n=%zu m=%zu e=%d\n",n,m,e);FILE*f=fopen("bad.zst","wb");fwrite(z,1,m,f);fclose(f);return 1;}
  uint32_t tries=n>30000?6:40;uint8_t*q=malloc(n?n:1);
  for(uint32_t t=0;t<tries;t++){memcpy(x,z,m);uint32_t k=1+rnd()%3;size_t m2=m;while(k--){uint32_t w=rnd()%4;size_t at=rnd()%4==0?rnd()%m:rnd()%(m<60?m:60);if(w==0)x[at]^=1u<<rnd()%8;else if(w==1)x[at]=rnd();else if(w==2)x[at]=rnd()%2?0:255;else if(m2>8&&rnd()%4==0)m2-=rnd()%8;}
   uint8_t*y=malloc(m2);memcpy(y,x,m2);__msan_allocated_memory(o,n?n:1);memset(q,0,n?n:1);ZstdError a=zstd_decompress(y,m2,o,n);size_t b=ZSTD_decompressDCtx(dc,q,n,y,m2);__msan_unpoison(q,n);bool rok=!ZSTD_isError(b)&&b==n;mut++;weok+=!a;refok+=rok;
   if(!a)__msan_check_mem_is_initialized(o,n);if(!a&&rok){both++;if(memcmp(o,q,n)){printf("DIFFERENT bytes\n");FILE*f=fopen("bad.zst","wb");fwrite(y,1,m2,f);fclose(f);return 1;}}else if((!a)!=rok){static int kinds[2][64];int ek=ZSTD_isError(b)?ZSTD_getErrorCode(b)&63:0;if(ek==0?kinds[0][a]++<1:kinds[1][ek]++<1){char nm[64];snprintf(nm,64,"d_%s_%d.zst",ek?"ours":"ref",ek?ek:(int)a);FILE*f=fopen(nm,"wb");fwrite(y,1,m2,f);fclose(f);f=fopen("d_orig.zst","wb");fwrite(z,1,m,f);fclose(f);char cm[200];snprintf(cm,200,"cp d_orig.zst %s.orig",nm);system(cm);}if(differ++,(ek==0?kinds[0][a]:kinds[1][ek])==1)printf("  only %s accepts: n=%zu m=%zu ours=%d ref=%s\n",rok?"libzstd":"buster",n,m2,a,ZSTD_isError(b)?ZSTD_getErrorName(b):"ok");}
   free(y);}
  free(q);free(o);free(x);free(z);free(in);}
 printf("%lu valid right; %lu changed: buster takes %lu, libzstd %lu, both %lu, only one %lu\n",good,mut,weok,refok,both,differ);ZSTD_freeCCtx(cc);ZSTD_freeDCtx(dc);return 0;}
