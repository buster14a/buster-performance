#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
extern __m512i a_f_mask8_mask8(const __m512i*, uint64_t); extern __m512i b_f_mask8_mask8(const __m512i*, uint64_t);
extern __m512i a_f_mask8_maskz8(const __m512i*, uint64_t); extern __m512i b_f_mask8_maskz8(const __m512i*, uint64_t);
extern __m512i a_f_maskz8_mask8(const __m512i*, uint64_t); extern __m512i b_f_maskz8_mask8(const __m512i*, uint64_t);
extern __m512i a_f_maskz8_maskz8(const __m512i*, uint64_t); extern __m512i b_f_maskz8_maskz8(const __m512i*, uint64_t);
extern __m512i a_f_mask8_mask16(const __m512i*, uint64_t); extern __m512i b_f_mask8_mask16(const __m512i*, uint64_t);
extern __m512i a_f_mask8_maskz16(const __m512i*, uint64_t); extern __m512i b_f_mask8_maskz16(const __m512i*, uint64_t);
extern __m512i a_f_maskz8_mask16(const __m512i*, uint64_t); extern __m512i b_f_maskz8_mask16(const __m512i*, uint64_t);
extern __m512i a_f_maskz8_maskz16(const __m512i*, uint64_t); extern __m512i b_f_maskz8_maskz16(const __m512i*, uint64_t);
extern __m512i a_f_mask8_mask32(const __m512i*, uint64_t); extern __m512i b_f_mask8_mask32(const __m512i*, uint64_t);
extern __m512i a_f_mask8_maskz32(const __m512i*, uint64_t); extern __m512i b_f_mask8_maskz32(const __m512i*, uint64_t);
extern __m512i a_f_maskz8_mask32(const __m512i*, uint64_t); extern __m512i b_f_maskz8_mask32(const __m512i*, uint64_t);
extern __m512i a_f_maskz8_maskz32(const __m512i*, uint64_t); extern __m512i b_f_maskz8_maskz32(const __m512i*, uint64_t);
extern __m512i a_f_mask8_mask64(const __m512i*, uint64_t); extern __m512i b_f_mask8_mask64(const __m512i*, uint64_t);
extern __m512i a_f_mask8_maskz64(const __m512i*, uint64_t); extern __m512i b_f_mask8_maskz64(const __m512i*, uint64_t);
extern __m512i a_f_maskz8_mask64(const __m512i*, uint64_t); extern __m512i b_f_maskz8_mask64(const __m512i*, uint64_t);
extern __m512i a_f_maskz8_maskz64(const __m512i*, uint64_t); extern __m512i b_f_maskz8_maskz64(const __m512i*, uint64_t);
extern __m512i a_f_mask16_mask8(const __m512i*, uint64_t); extern __m512i b_f_mask16_mask8(const __m512i*, uint64_t);
extern __m512i a_f_mask16_maskz8(const __m512i*, uint64_t); extern __m512i b_f_mask16_maskz8(const __m512i*, uint64_t);
extern __m512i a_f_maskz16_mask8(const __m512i*, uint64_t); extern __m512i b_f_maskz16_mask8(const __m512i*, uint64_t);
extern __m512i a_f_maskz16_maskz8(const __m512i*, uint64_t); extern __m512i b_f_maskz16_maskz8(const __m512i*, uint64_t);
extern __m512i a_f_mask16_mask16(const __m512i*, uint64_t); extern __m512i b_f_mask16_mask16(const __m512i*, uint64_t);
extern __m512i a_f_mask16_maskz16(const __m512i*, uint64_t); extern __m512i b_f_mask16_maskz16(const __m512i*, uint64_t);
extern __m512i a_f_maskz16_mask16(const __m512i*, uint64_t); extern __m512i b_f_maskz16_mask16(const __m512i*, uint64_t);
extern __m512i a_f_maskz16_maskz16(const __m512i*, uint64_t); extern __m512i b_f_maskz16_maskz16(const __m512i*, uint64_t);
extern __m512i a_f_mask16_mask32(const __m512i*, uint64_t); extern __m512i b_f_mask16_mask32(const __m512i*, uint64_t);
extern __m512i a_f_mask16_maskz32(const __m512i*, uint64_t); extern __m512i b_f_mask16_maskz32(const __m512i*, uint64_t);
extern __m512i a_f_maskz16_mask32(const __m512i*, uint64_t); extern __m512i b_f_maskz16_mask32(const __m512i*, uint64_t);
extern __m512i a_f_maskz16_maskz32(const __m512i*, uint64_t); extern __m512i b_f_maskz16_maskz32(const __m512i*, uint64_t);
extern __m512i a_f_mask16_mask64(const __m512i*, uint64_t); extern __m512i b_f_mask16_mask64(const __m512i*, uint64_t);
extern __m512i a_f_mask16_maskz64(const __m512i*, uint64_t); extern __m512i b_f_mask16_maskz64(const __m512i*, uint64_t);
extern __m512i a_f_maskz16_mask64(const __m512i*, uint64_t); extern __m512i b_f_maskz16_mask64(const __m512i*, uint64_t);
extern __m512i a_f_maskz16_maskz64(const __m512i*, uint64_t); extern __m512i b_f_maskz16_maskz64(const __m512i*, uint64_t);
extern __m512i a_f_mask32_mask8(const __m512i*, uint64_t); extern __m512i b_f_mask32_mask8(const __m512i*, uint64_t);
extern __m512i a_f_mask32_maskz8(const __m512i*, uint64_t); extern __m512i b_f_mask32_maskz8(const __m512i*, uint64_t);
extern __m512i a_f_maskz32_mask8(const __m512i*, uint64_t); extern __m512i b_f_maskz32_mask8(const __m512i*, uint64_t);
extern __m512i a_f_maskz32_maskz8(const __m512i*, uint64_t); extern __m512i b_f_maskz32_maskz8(const __m512i*, uint64_t);
extern __m512i a_f_mask32_mask16(const __m512i*, uint64_t); extern __m512i b_f_mask32_mask16(const __m512i*, uint64_t);
extern __m512i a_f_mask32_maskz16(const __m512i*, uint64_t); extern __m512i b_f_mask32_maskz16(const __m512i*, uint64_t);
extern __m512i a_f_maskz32_mask16(const __m512i*, uint64_t); extern __m512i b_f_maskz32_mask16(const __m512i*, uint64_t);
extern __m512i a_f_maskz32_maskz16(const __m512i*, uint64_t); extern __m512i b_f_maskz32_maskz16(const __m512i*, uint64_t);
extern __m512i a_f_mask32_mask32(const __m512i*, uint64_t); extern __m512i b_f_mask32_mask32(const __m512i*, uint64_t);
extern __m512i a_f_mask32_maskz32(const __m512i*, uint64_t); extern __m512i b_f_mask32_maskz32(const __m512i*, uint64_t);
extern __m512i a_f_maskz32_mask32(const __m512i*, uint64_t); extern __m512i b_f_maskz32_mask32(const __m512i*, uint64_t);
extern __m512i a_f_maskz32_maskz32(const __m512i*, uint64_t); extern __m512i b_f_maskz32_maskz32(const __m512i*, uint64_t);
extern __m512i a_f_mask32_mask64(const __m512i*, uint64_t); extern __m512i b_f_mask32_mask64(const __m512i*, uint64_t);
extern __m512i a_f_mask32_maskz64(const __m512i*, uint64_t); extern __m512i b_f_mask32_maskz64(const __m512i*, uint64_t);
extern __m512i a_f_maskz32_mask64(const __m512i*, uint64_t); extern __m512i b_f_maskz32_mask64(const __m512i*, uint64_t);
extern __m512i a_f_maskz32_maskz64(const __m512i*, uint64_t); extern __m512i b_f_maskz32_maskz64(const __m512i*, uint64_t);
extern __m512i a_f_mask64_mask8(const __m512i*, uint64_t); extern __m512i b_f_mask64_mask8(const __m512i*, uint64_t);
extern __m512i a_f_mask64_maskz8(const __m512i*, uint64_t); extern __m512i b_f_mask64_maskz8(const __m512i*, uint64_t);
extern __m512i a_f_maskz64_mask8(const __m512i*, uint64_t); extern __m512i b_f_maskz64_mask8(const __m512i*, uint64_t);
extern __m512i a_f_maskz64_maskz8(const __m512i*, uint64_t); extern __m512i b_f_maskz64_maskz8(const __m512i*, uint64_t);
extern __m512i a_f_mask64_mask16(const __m512i*, uint64_t); extern __m512i b_f_mask64_mask16(const __m512i*, uint64_t);
extern __m512i a_f_mask64_maskz16(const __m512i*, uint64_t); extern __m512i b_f_mask64_maskz16(const __m512i*, uint64_t);
extern __m512i a_f_maskz64_mask16(const __m512i*, uint64_t); extern __m512i b_f_maskz64_mask16(const __m512i*, uint64_t);
extern __m512i a_f_maskz64_maskz16(const __m512i*, uint64_t); extern __m512i b_f_maskz64_maskz16(const __m512i*, uint64_t);
extern __m512i a_f_mask64_mask32(const __m512i*, uint64_t); extern __m512i b_f_mask64_mask32(const __m512i*, uint64_t);
extern __m512i a_f_mask64_maskz32(const __m512i*, uint64_t); extern __m512i b_f_mask64_maskz32(const __m512i*, uint64_t);
extern __m512i a_f_maskz64_mask32(const __m512i*, uint64_t); extern __m512i b_f_maskz64_mask32(const __m512i*, uint64_t);
extern __m512i a_f_maskz64_maskz32(const __m512i*, uint64_t); extern __m512i b_f_maskz64_maskz32(const __m512i*, uint64_t);
extern __m512i a_f_mask64_mask64(const __m512i*, uint64_t); extern __m512i b_f_mask64_mask64(const __m512i*, uint64_t);
extern __m512i a_f_mask64_maskz64(const __m512i*, uint64_t); extern __m512i b_f_mask64_maskz64(const __m512i*, uint64_t);
extern __m512i a_f_maskz64_mask64(const __m512i*, uint64_t); extern __m512i b_f_maskz64_mask64(const __m512i*, uint64_t);
extern __m512i a_f_maskz64_maskz64(const __m512i*, uint64_t); extern __m512i b_f_maskz64_maskz64(const __m512i*, uint64_t);
static uint64_t s=88172645463325252ull; static uint64_t r(void){s^=s<<13;s^=s>>7;s^=s<<17;return s*0x2545F4914F6CDD1Dull;}
int main(void){
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask8_mask8((void*)v,m), y=b_f_mask8_mask8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask8_mask8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask8_maskz8((void*)v,m), y=b_f_mask8_maskz8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask8_maskz8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz8_mask8((void*)v,m), y=b_f_maskz8_mask8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz8_mask8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz8_maskz8((void*)v,m), y=b_f_maskz8_maskz8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz8_maskz8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask8_mask16((void*)v,m), y=b_f_mask8_mask16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask8_mask16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask8_maskz16((void*)v,m), y=b_f_mask8_maskz16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask8_maskz16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz8_mask16((void*)v,m), y=b_f_maskz8_mask16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz8_mask16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz8_maskz16((void*)v,m), y=b_f_maskz8_maskz16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz8_maskz16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask8_mask32((void*)v,m), y=b_f_mask8_mask32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask8_mask32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask8_maskz32((void*)v,m), y=b_f_mask8_maskz32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask8_maskz32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz8_mask32((void*)v,m), y=b_f_maskz8_mask32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz8_mask32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz8_maskz32((void*)v,m), y=b_f_maskz8_maskz32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz8_maskz32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask8_mask64((void*)v,m), y=b_f_mask8_mask64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask8_mask64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask8_maskz64((void*)v,m), y=b_f_mask8_maskz64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask8_maskz64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz8_mask64((void*)v,m), y=b_f_maskz8_mask64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz8_mask64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz8_maskz64((void*)v,m), y=b_f_maskz8_maskz64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz8_maskz64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask16_mask8((void*)v,m), y=b_f_mask16_mask8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask16_mask8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask16_maskz8((void*)v,m), y=b_f_mask16_maskz8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask16_maskz8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz16_mask8((void*)v,m), y=b_f_maskz16_mask8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz16_mask8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz16_maskz8((void*)v,m), y=b_f_maskz16_maskz8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz16_maskz8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask16_mask16((void*)v,m), y=b_f_mask16_mask16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask16_mask16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask16_maskz16((void*)v,m), y=b_f_mask16_maskz16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask16_maskz16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz16_mask16((void*)v,m), y=b_f_maskz16_mask16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz16_mask16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz16_maskz16((void*)v,m), y=b_f_maskz16_maskz16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz16_maskz16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask16_mask32((void*)v,m), y=b_f_mask16_mask32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask16_mask32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask16_maskz32((void*)v,m), y=b_f_mask16_maskz32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask16_maskz32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz16_mask32((void*)v,m), y=b_f_maskz16_mask32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz16_mask32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz16_maskz32((void*)v,m), y=b_f_maskz16_maskz32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz16_maskz32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask16_mask64((void*)v,m), y=b_f_mask16_mask64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask16_mask64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask16_maskz64((void*)v,m), y=b_f_mask16_maskz64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask16_maskz64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz16_mask64((void*)v,m), y=b_f_maskz16_mask64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz16_mask64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz16_maskz64((void*)v,m), y=b_f_maskz16_maskz64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz16_maskz64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask32_mask8((void*)v,m), y=b_f_mask32_mask8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask32_mask8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask32_maskz8((void*)v,m), y=b_f_mask32_maskz8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask32_maskz8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz32_mask8((void*)v,m), y=b_f_maskz32_mask8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz32_mask8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz32_maskz8((void*)v,m), y=b_f_maskz32_maskz8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz32_maskz8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask32_mask16((void*)v,m), y=b_f_mask32_mask16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask32_mask16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask32_maskz16((void*)v,m), y=b_f_mask32_maskz16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask32_maskz16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz32_mask16((void*)v,m), y=b_f_maskz32_mask16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz32_mask16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz32_maskz16((void*)v,m), y=b_f_maskz32_maskz16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz32_maskz16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask32_mask32((void*)v,m), y=b_f_mask32_mask32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask32_mask32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask32_maskz32((void*)v,m), y=b_f_mask32_maskz32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask32_maskz32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz32_mask32((void*)v,m), y=b_f_maskz32_mask32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz32_mask32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz32_maskz32((void*)v,m), y=b_f_maskz32_maskz32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz32_maskz32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask32_mask64((void*)v,m), y=b_f_mask32_mask64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask32_mask64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask32_maskz64((void*)v,m), y=b_f_mask32_maskz64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask32_maskz64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz32_mask64((void*)v,m), y=b_f_maskz32_mask64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz32_mask64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz32_maskz64((void*)v,m), y=b_f_maskz32_maskz64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz32_maskz64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask64_mask8((void*)v,m), y=b_f_mask64_mask8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask64_mask8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask64_maskz8((void*)v,m), y=b_f_mask64_maskz8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask64_maskz8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz64_mask8((void*)v,m), y=b_f_maskz64_mask8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz64_mask8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz64_maskz8((void*)v,m), y=b_f_maskz64_maskz8((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz64_maskz8 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask64_mask16((void*)v,m), y=b_f_mask64_mask16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask64_mask16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask64_maskz16((void*)v,m), y=b_f_mask64_maskz16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask64_maskz16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz64_mask16((void*)v,m), y=b_f_maskz64_mask16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz64_mask16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz64_maskz16((void*)v,m), y=b_f_maskz64_maskz16((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz64_maskz16 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask64_mask32((void*)v,m), y=b_f_mask64_mask32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask64_mask32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask64_maskz32((void*)v,m), y=b_f_mask64_maskz32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask64_maskz32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz64_mask32((void*)v,m), y=b_f_maskz64_mask32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz64_mask32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz64_maskz32((void*)v,m), y=b_f_maskz64_maskz32((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz64_maskz32 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask64_mask64((void*)v,m), y=b_f_mask64_mask64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask64_mask64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_mask64_maskz64((void*)v,m), y=b_f_mask64_maskz64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_mask64_maskz64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz64_mask64((void*)v,m), y=b_f_maskz64_mask64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz64_mask64 wrong %d of 2000\n",bad);}
{int bad=0; for(int i=0;i<2000;i++){ uint64_t v[16]; for(int k=0;k<16;k++) v[k]=r(); uint64_t m=r(); __m512i x=a_f_maskz64_maskz64((void*)v,m), y=b_f_maskz64_maskz64((void*)v,m); bad+=memcmp(&x,&y,64)!=0; } if(bad) printf("f_maskz64_maskz64 wrong %d of 2000\n",bad);}
return 0;}
