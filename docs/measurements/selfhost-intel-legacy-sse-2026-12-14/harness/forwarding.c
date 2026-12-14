#include <stdio.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static _Alignas(64) char buf[8192];
#define N 10000000
#define B16 "mov %%dl,0x0(%[b])\n mov %%dl,0x1(%[b])\n mov %%dl,0x2(%[b])\n mov %%dl,0x3(%[b])\n mov %%dl,0x4(%[b])\n mov %%dl,0x5(%[b])\n mov %%dl,0x6(%[b])\n mov %%dl,0x7(%[b])\n" \
            "mov %%dl,0x8(%[b])\n mov %%dl,0x9(%[b])\n mov %%dl,0xa(%[b])\n mov %%dl,0xb(%[b])\n mov %%dl,0xc(%[b])\n mov %%dl,0xd(%[b])\n mov %%dl,0xe(%[b])\n mov %%dl,0xf(%[b])\n"
#define T(name, body) static void name(void){ char*b=buf+2048; for(long i=0;i<N;i++) __asm__ volatile(body :: [b]"r"(b), "d"(i) : "xmm16","memory"); }
T(bytes_then_load16, B16 "vmovdqu64 0x0(%[b]),%%xmm16\n vmovdqu64 %%xmm16,0x400(%[b])\n")
T(bytes_only,        B16 "vmovdqu64 0x400(%[b]),%%xmm16\n vmovdqu64 %%xmm16,0x440(%[b])\n")
T(z_store_load_split,  "vmovdqu64 %%zmm16,0x90(%[b])\n vmovdqu64 0x90(%[b]),%%zmm16\n")
T(z_store_load_align,  "vmovdqu64 %%zmm16,0x80(%[b])\n vmovdqu64 0x80(%[b]),%%zmm16\n")
T(x_into_z_load,      "vmovdqu64 %%xmm16,0x80(%[b])\n vmovdqu64 0x80(%[b]),%%zmm16\n")
T(z_store_split_only, "vmovdqu64 %%zmm16,0x90(%[b])\n")
T(z_store_align_only, "vmovdqu64 %%zmm16,0x80(%[b])\n")
static void run(const char*n, void(*f)(void)){ double s=now(); f(); double e=now(); printf("%-22s %6.2f ns/iter\n", n, (e-s)/N*1e9); }
int main(void){ for(int r=0;r<2;r++){ run("16 byte st + 16B load",bytes_then_load16); run("16 byte st, other load",bytes_only); run("zmm st+ld, line split",z_store_load_split); run("zmm st+ld, aligned",z_store_load_align); run("xmm st, zmm ld",x_into_z_load); run("zmm st split",z_store_split_only); run("zmm st aligned",z_store_align_only);} return 0; }
