#include <stdio.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
#define N 20000000
#define BODY(dirty, ins) for(long i=0;i<N;i++) __asm__ volatile(dirty \
  ins " %%xmm15,%%xmm14\n" ins " %%xmm14,%%xmm13\n" ins " %%xmm13,%%xmm12\n" ins " %%xmm12,%%xmm15\n" ::: "xmm12","xmm13","xmm14","xmm15","xmm0","xmm16","memory");
static void zmm_legacy(void){ BODY("vpaddd %%zmm0,%%zmm0,%%zmm0\n", "movdqa") }
static void ymm_legacy(void){ BODY("vpaddd %%ymm0,%%ymm0,%%ymm0\n", "movdqa") }
static void zmm16_legacy(void){ BODY("vpaddd %%zmm16,%%zmm16,%%zmm16\n", "movdqa") }
static void clean_legacy(void){ BODY("vzeroupper\n", "movdqa") }
static void zmm_vex(void){ BODY("vpaddd %%zmm0,%%zmm0,%%zmm0\n", "vmovdqa") }
static void run(const char*n, void(*f)(void)){ double s=now(); f(); double e=now(); printf("%-26s %6.2f ns/iter (4 reg moves)\n", n, (e-s)/N*1e9); }
int main(void){ run("zmm0 dirty, legacy",zmm_legacy); run("ymm0 dirty, legacy",ymm_legacy); run("only zmm16 dirty, legacy",zmm16_legacy); run("vzeroupper, legacy",clean_legacy); run("zmm0 dirty, VEX",zmm_vex); return 0; }
