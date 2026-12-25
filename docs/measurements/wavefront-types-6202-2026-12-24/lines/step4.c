// step3 OUT UNIT PROG ARGS...: as step2, and in how many units each 64-byte line ran: a unit starts where address UNIT (hex) runs.
// step2 OUT PROG ARGS...: single-steps PROG; for each address below 64 MiB how often it ran, how often its line missed a 32 KiB 8-way L1I, and how
// often a conditional jump there was mispredicted by a 64 Ki-entry gshare beside a bimodal table, the better one chosen per address (a model, not Zen 5's).
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <sys/personality.h>
#define M (1u<<26)
static uint32_t set[64][8], hist; static uint8_t g[1<<16], b[1<<16], c[1<<16];
int main(int argc,char**argv){
  uint32_t*n=calloc(M,4),*mi=calloc(M,4),*mp=calloc(M,4); uint8_t*k=calloc(M,1); pid_t p=fork();
  if(!p){personality(ADDR_NO_RANDOMIZE);ptrace(PTRACE_TRACEME,0,0,0);execv(argv[3],argv+3);_exit(127);}
  uint32_t unit=strtoul(argv[2],0,16),now=1; uint32_t*seen=calloc(M>>3,4),*in=calloc(M>>3,4);
  int s;waitpid(p,&s,0);uint64_t tot=0,misses=0,bad=0,cond=0;uint32_t last=0,lastline=~0u;
  while(!WIFEXITED(s)&&!WIFSIGNALED(s)){struct user_regs_struct r;ptrace(PTRACE_GETREGS,p,0,&r);uint64_t a=r.rip;
    if(last&&k[last]==2){uint32_t len=k[last+1]; /*unused*/ (void)len;}
    if(a<M){
      if(last&&(k[last]&0x80)){ uint32_t fall=last+(k[last]&15); int t=a!=fall; uint32_t gi=((last*2654435761u>>16)^hist)&0xffff,bi=(last*2654435761u>>16)&0xffff;
        int pg=g[gi]>=2,pb=b[bi]>=2,pr=c[bi]>=2?pg:pb; cond++; if(pr!=t){bad++;mp[last]++;}
        if(pg!=pb){ if(pg==t){if(c[bi]<3)c[bi]++;}else if(c[bi])c[bi]--; }
        if(t){if(g[gi]<3)g[gi]++;if(b[bi]<3)b[bi]++;}else{if(g[gi])g[gi]--;if(b[bi])b[bi]--;} hist=(hist<<1|t)&0xffff; }
      if(!k[a]){ errno=0; uint64_t w=ptrace(PTRACE_PEEKTEXT,p,(void*)a,0); uint8_t*o=(uint8_t*)&w; k[a]=1; if((o[0]&0xf0)==0x70)k[a]=0x80|2; else if(o[0]==0x0f&&(o[1]&0xf0)==0x80)k[a]=0x80|6; }
      if(a==unit)now++; n[a]++; uint32_t line=a>>6; if(seen[a>>3]!=now){seen[a>>3]=now;in[a>>3]++;} if(line!=lastline){uint32_t*q=set[line&63];int j=0;while(j<8&&q[j]!=line)j++;if(j==8){j=7;misses++;mi[a]++;}memmove(q+1,q,j*4);q[0]=line;lastline=line;}
      last=a;} else last=0;
    tot++; int gg=WSTOPSIG(s);if(ptrace(PTRACE_SINGLESTEP,p,0,gg==SIGTRAP?0:gg))break;if(waitpid(p,&s,0)<0)break;}
  FILE*f=fopen(argv[1],"w");for(uint32_t i=0;i<M;i++)if(n[i])fprintf(f,"%x %u %u %u\n",i,n[i],mi[i],mp[i]);fclose(f);
  char o[512];snprintf(o,sizeof o,"%s.lines",argv[1]);f=fopen(o,"w");for(uint32_t i=0;i<(M>>3);i++)if(in[i])fprintf(f,"%x %u\n",i,in[i]);fclose(f);fprintf(stderr,"units %u ",now-1);
  fprintf(stderr,"steps %lu l1i misses %lu conditional %lu mispredicted %lu exit %d\n",tot,misses,cond,bad,WIFEXITED(s)?WEXITSTATUS(s):-1);return 0;}
