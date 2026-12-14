#include <stdio.h>
#include <stdint.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static _Alignas(64) char buf[4096];
#define N 20000000
#define COPY(ins) \
  ins " -0x40+%[b],%%xmm15\n" ins " %%xmm15,0x0+%[b]\n" ins " -0x30+%[b],%%xmm15\n" ins " %%xmm15,0x10+%[b]\n" \
  ins " -0x20+%[b],%%xmm15\n" ins " %%xmm15,0x20+%[b]\n" ins " -0x10+%[b],%%xmm15\n" ins " %%xmm15,0x30+%[b]\n"
#define LOOP(name, pre, ins) static void name(void){ char *b = buf+1024; for(long i=0;i<N;i++){ __asm__ volatile( pre \
  "vmovdqu64 0x0+%[b],%%zmm1\n vpaddd %%zmm1,%%zmm1,%%zmm0\n vmovdqu64 %%zmm0,-0x40+%[b]\n" COPY(ins) \
  :: [b]"m"(*(char(*)[128])b) : "xmm15","xmm0","xmm1","memory");} }
LOOP(legacy_sse, "", "movdqu")
LOOP(vex_128, "", "vmovdqu")
LOOP(legacy_vzu, "vzeroupper\n", "movdqu")
static void run(const char*n, void(*f)(void)){ double s=now(); f(); double e=now(); printf("%-14s %6.2f ns/iter\n", n, (e-s)/N*1e9); }
int main(void){ for(int r=0;r<2;r++){ run("legacy movdqu",legacy_sse); run("vex vmovdqu",vex_128); run("vzeroupper+legacy",legacy_vzu);} return 0; }
