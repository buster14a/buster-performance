#include <stdint.h>
uint64_t collatz_asis_lea_0(uint64_t);
uint64_t collatz_asis_lea_16(uint64_t);
uint64_t collatz_asis_lea_32(uint64_t);
uint64_t collatz_asis_lea_48(uint64_t);
uint64_t collatz_all_lea_0(uint64_t);
uint64_t collatz_all_lea_16(uint64_t);
uint64_t collatz_all_lea_32(uint64_t);
uint64_t collatz_all_lea_48(uint64_t);
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>
uint64_t collatz_asis_0(uint64_t);
uint64_t collatz_asis_16(uint64_t);
uint64_t collatz_asis_32(uint64_t);
uint64_t collatz_asis_48(uint64_t);
uint64_t collatz_rotated_0(uint64_t);
uint64_t collatz_rotated_16(uint64_t);
uint64_t collatz_rotated_32(uint64_t);
uint64_t collatz_rotated_48(uint64_t);
uint64_t collatz_rotated_cmov_0(uint64_t);
uint64_t collatz_rotated_cmov_16(uint64_t);
uint64_t collatz_rotated_cmov_32(uint64_t);
uint64_t collatz_rotated_cmov_48(uint64_t);
int sieve_asis_0(uint8_t*,int);
int sieve_asis_16(uint8_t*,int);
int sieve_asis_32(uint8_t*,int);
int sieve_asis_48(uint8_t*,int);
int sieve_rotated_0(uint8_t*,int);
int sieve_rotated_16(uint8_t*,int);
int sieve_rotated_32(uint8_t*,int);
int sieve_rotated_48(uint8_t*,int);
static double now(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
int main(void){uint8_t*f=malloc(1000000);uint64_t r;double best[28];for(int i=0;i<28;i++)best[i]=1e9;
for(int q=0;q<7;q++){double t;int i=0;
t=now();r=collatz_asis_0(300000);if(r!=442)printf("WRONG collatz_asis_0 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_asis_16(300000);if(r!=442)printf("WRONG collatz_asis_16 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_asis_32(300000);if(r!=442)printf("WRONG collatz_asis_32 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_asis_48(300000);if(r!=442)printf("WRONG collatz_asis_48 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_rotated_0(300000);if(r!=442)printf("WRONG collatz_rotated_0 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_rotated_16(300000);if(r!=442)printf("WRONG collatz_rotated_16 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_rotated_32(300000);if(r!=442)printf("WRONG collatz_rotated_32 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_rotated_48(300000);if(r!=442)printf("WRONG collatz_rotated_48 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_rotated_cmov_0(300000);if(r!=442)printf("WRONG collatz_rotated_cmov_0 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_rotated_cmov_16(300000);if(r!=442)printf("WRONG collatz_rotated_cmov_16 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_rotated_cmov_32(300000);if(r!=442)printf("WRONG collatz_rotated_cmov_32 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_rotated_cmov_48(300000);if(r!=442)printf("WRONG collatz_rotated_cmov_48 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=0;for(int k=0;k<12;k++)r+=sieve_asis_0(f,1000000);if(r!=941976)printf("WRONG sieve_asis_0 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=0;for(int k=0;k<12;k++)r+=sieve_asis_16(f,1000000);if(r!=941976)printf("WRONG sieve_asis_16 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=0;for(int k=0;k<12;k++)r+=sieve_asis_32(f,1000000);if(r!=941976)printf("WRONG sieve_asis_32 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=0;for(int k=0;k<12;k++)r+=sieve_asis_48(f,1000000);if(r!=941976)printf("WRONG sieve_asis_48 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=0;for(int k=0;k<12;k++)r+=sieve_rotated_0(f,1000000);if(r!=941976)printf("WRONG sieve_rotated_0 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=0;for(int k=0;k<12;k++)r+=sieve_rotated_16(f,1000000);if(r!=941976)printf("WRONG sieve_rotated_16 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=0;for(int k=0;k<12;k++)r+=sieve_rotated_32(f,1000000);if(r!=941976)printf("WRONG sieve_rotated_32 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=0;for(int k=0;k<12;k++)r+=sieve_rotated_48(f,1000000);if(r!=941976)printf("WRONG sieve_rotated_48 %llu\n",(unsigned long long)r);t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_asis_lea_0(300000);if(r!=442)printf("WRONG collatz_asis_lea_0\n");t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_asis_lea_16(300000);if(r!=442)printf("WRONG collatz_asis_lea_16\n");t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_asis_lea_32(300000);if(r!=442)printf("WRONG collatz_asis_lea_32\n");t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_asis_lea_48(300000);if(r!=442)printf("WRONG collatz_asis_lea_48\n");t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_all_lea_0(300000);if(r!=442)printf("WRONG collatz_all_lea_0\n");t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_all_lea_16(300000);if(r!=442)printf("WRONG collatz_all_lea_16\n");t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_all_lea_32(300000);if(r!=442)printf("WRONG collatz_all_lea_32\n");t=now()-t;if(t<best[i])best[i]=t;i++;
t=now();r=collatz_all_lea_48(300000);if(r!=442)printf("WRONG collatz_all_lea_48\n");t=now()-t;if(t<best[i])best[i]=t;i++;
}
int i=0;printf("collatz asis 0 %.2f ms\n",best[i++]);printf("collatz asis 16 %.2f ms\n",best[i++]);printf("collatz asis 32 %.2f ms\n",best[i++]);printf("collatz asis 48 %.2f ms\n",best[i++]);printf("collatz rotated 0 %.2f ms\n",best[i++]);printf("collatz rotated 16 %.2f ms\n",best[i++]);printf("collatz rotated 32 %.2f ms\n",best[i++]);printf("collatz rotated 48 %.2f ms\n",best[i++]);printf("collatz rotated_cmov 0 %.2f ms\n",best[i++]);printf("collatz rotated_cmov 16 %.2f ms\n",best[i++]);printf("collatz rotated_cmov 32 %.2f ms\n",best[i++]);printf("collatz rotated_cmov 48 %.2f ms\n",best[i++]);printf("sieve asis 0 %.2f ms\n",best[i++]);printf("sieve asis 16 %.2f ms\n",best[i++]);printf("sieve asis 32 %.2f ms\n",best[i++]);printf("sieve asis 48 %.2f ms\n",best[i++]);printf("sieve rotated 0 %.2f ms\n",best[i++]);printf("sieve rotated 16 %.2f ms\n",best[i++]);printf("sieve rotated 32 %.2f ms\n",best[i++]);printf("sieve rotated 48 %.2f ms\n",best[i++]);printf("collatz asis_lea 0 %.2f ms\n",best[i++]);printf("collatz asis_lea 16 %.2f ms\n",best[i++]);printf("collatz asis_lea 32 %.2f ms\n",best[i++]);printf("collatz asis_lea 48 %.2f ms\n",best[i++]);printf("collatz all_lea 0 %.2f ms\n",best[i++]);printf("collatz all_lea 16 %.2f ms\n",best[i++]);printf("collatz all_lea 32 %.2f ms\n",best[i++]);printf("collatz all_lea 48 %.2f ms\n",best[i++]);return 0;}
