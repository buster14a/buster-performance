#define _GNU_SOURCE
#include <elf.h>
#include <fcntl.h>
#include <immintrin.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
extern size_t ZSTD_decompress(void*, size_t, const void*, size_t);
extern int uncompress(unsigned char*, unsigned long*, const unsigned char*, unsigned long);
#include <buster/compiler/inflate.c>
#include "stdint.h"
#include <buster/base.h>
#include <buster/compiler/zstd_decompress.c>
static uint64_t now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000ull+(uint64_t)t.tv_nsec;}
static int cmp(const void*a,const void*b){uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;return x<y?-1:x>y;}
int main(int argc,char**argv){
 uint64_t out=0,ta=0,tb=0,in=0;
 for(int f=1;f<argc;f++){int fd=open(argv[f],O_RDONLY);struct stat s;fstat(fd,&s);const uint8_t*b=mmap(0,s.st_size,PROT_READ,MAP_PRIVATE|MAP_POPULATE,fd,0);
  const Elf64_Ehdr*h=(const void*)b;const Elf64_Shdr*sh=(const void*)(b+h->e_shoff);
  for(int i=1;i<h->e_shnum;i++) if(sh[i].sh_flags&SHF_COMPRESSED){Elf64_Chdr c;memcpy(&c,b+sh[i].sh_offset,sizeof c);const uint8_t*p=b+sh[i].sh_offset+sizeof c;size_t n=sh[i].sh_size-sizeof c;
   uint8_t*x=malloc(c.ch_size+64),*y=malloc(c.ch_size+64);memset(x,1,c.ch_size+64);memset(y,2,c.ch_size+64);uint64_t A[15],B[15];
   for(int r=0;r<15;r++){uint64_t t=now();bool ok=c.ch_type==ELFCOMPRESS_ZSTD?zstd_decompress(p,n,x,c.ch_size)==ZSTD_ERROR_NONE:inflate_zlib(p,n,x,c.ch_size)==INFLATE_ERROR_NONE;A[r]=now()-t;if(!ok)return 1;
    t=now();if(c.ch_type==ELFCOMPRESS_ZSTD){if(ZSTD_decompress(y,c.ch_size,p,n)!=c.ch_size)return 2;}else{unsigned long l=c.ch_size;if(uncompress(y,&l,p,n))return 3;}B[r]=now()-t;}
   if(memcmp(x,y,c.ch_size))return 4;qsort(A,15,8,cmp);qsort(B,15,8,cmp);ta+=A[7];tb+=B[7];out+=c.ch_size;in+=n;free(x);free(y);}
 }
 printf("in %lu out %lu buster %.2f ms %.0f MB/s ref %.2f ms %.0f MB/s ratio %.2f\n",in,out,ta/1e6,out*1e3/ta,tb/1e6,out*1e3/tb,(double)ta/tb);}
