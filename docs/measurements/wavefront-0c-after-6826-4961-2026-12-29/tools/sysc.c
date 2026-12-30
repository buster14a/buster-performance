#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <x86intrin.h>
static int cmp(const void*a,const void*b){unsigned long long x=*(const unsigned long long*)a,y=*(const unsigned long long*)b;return x<y?-1:x>y;}
#define M(label,...) do{ unsigned long long t[401]; for(int i=0;i<401;i++){ unsigned a; unsigned long long s=__rdtscp(&a); __VA_ARGS__; t[i]=__rdtscp(&a)-s; } unsigned long long f=t[0]; qsort(t,401,8,cmp); printf("%-46s first %7llu median %7llu ns\n",label,(unsigned long long)(f/G),(unsigned long long)(t[200]/G)); }while(0)
int main(int c,char**v){
  double G=3.8; char b[65536]; struct stat st;
  M("getppid",syscall(SYS_getppid));
  for(int i=1;i<c;i++){ char l[300]; int d=open(v[i],O_RDONLY|O_DIRECTORY); if(d<0){printf("no %s\n",v[i]);continue;}
    const char*n=strlen(v[i])>30?v[i]+strlen(v[i])-30:v[i]; long tot=0,r; char*p; int e=0; 
    while((r=syscall(SYS_getdents64,d,b,sizeof b))>0){tot+=r; for(p=b;p<b+r;p+=*(unsigned short*)(p+16))e++;}
    printf("== %s entries %d bytes %ld\n",n,e,tot);
    snprintf(l,300,"openat missing %s",n); M(l,(void)!openat(d,"nothere.h",O_RDONLY));
    snprintf(l,300,"openat missing component %s",n); M(l,(void)!openat(d,"nothere/nothere.h",O_RDONLY));
    snprintf(l,300,"listing, whole %s",n); M(l,{lseek(d,0,SEEK_SET); while(syscall(SYS_getdents64,d,b,32768)>0);});
    snprintf(l,300,"listing, 4 KiB once %s",n); M(l,{lseek(d,0,SEEK_SET); syscall(SYS_getdents64,d,b,4096);});
    snprintf(l,300,"stat of the directory %s",n); M(l,stat(v[i],&st));
    snprintf(l,300,"fstat of its descriptor %s",n); M(l,fstat(d,&st));
    snprintf(l,300,"open and close it %s",n); M(l,close(open(v[i],O_RDONLY|O_DIRECTORY|O_CLOEXEC)));
  }
  int d=open("/usr/include",O_RDONLY|O_DIRECTORY); M("open and close stdio.h",close(openat(d,"stdio.h",O_RDONLY))); int f=openat(d,"stdio.h",O_RDONLY); M("fstat stdio.h",fstat(f,&st)); M("pread stdio.h",(void)!pread(f,b,65536,0)); M("pread stdio.h, 16 KiB asked, at its end",(void)!pread(f,b,16384,st.st_size));
}
