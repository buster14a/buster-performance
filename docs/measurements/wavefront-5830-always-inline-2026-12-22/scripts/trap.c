#define _GNU_SOURCE
#include <signal.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>
static unsigned long base,*cnt;static unsigned span;static unsigned long addrs[8192];static char names[8192][80];static int n;
static int (*real)(int,const struct sigaction*,struct sigaction*);
int sigaction(int s,const struct sigaction*a,struct sigaction*o){if(!real)real=dlsym(RTLD_NEXT,"sigaction");if(s==SIGTRAP&&a)return 0;return real(s,a,o);}
static void h(int s,siginfo_t*i,void*u){ucontext_t*c=u;unsigned long a=c->uc_mcontext.gregs[REG_RIP]-1;cnt[a-base]++;}
__attribute__((constructor))static void init(void){
 const char*f=getenv("TRAPS");if(!f)return;unsetenv("LD_PRELOAD");FILE*p=fopen(f,"r");unsigned long lo=-1,hi=0;
 while(fscanf(p,"%lx %79s",&addrs[n],names[n])==2){if(addrs[n]<lo)lo=addrs[n];if(addrs[n]>hi)hi=addrs[n];n++;}
 fclose(p);base=lo;span=hi-lo+1;cnt=mmap(0,span*8ul,3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0);
 mprotect((void*)(lo&~4095ul),((hi+4096)&~4095ul)-(lo&~4095ul),7);
 struct sigaction sa={.sa_sigaction=h,.sa_flags=SA_SIGINFO|SA_NODEFER};if(!real)real=dlsym(RTLD_NEXT,"sigaction");real(SIGTRAP,&sa,0);
 for(int i=0;i<n;i++){unsigned char*q=(void*)addrs[i];if(q[0]!=0x40||q[1]!=0x55){fprintf(stderr,"skip %s\n",names[i]);continue;}*q=0xcc;}
}
__attribute__((destructor))static void d(void){FILE*f=fopen(getenv("COUNTS"),"w");if(!f)return;for(int i=0;i<n;i++)if(cnt[addrs[i]-base])fprintf(f,"%lu %s\n",cnt[addrs[i]-base],names[i]);fclose(f);}
