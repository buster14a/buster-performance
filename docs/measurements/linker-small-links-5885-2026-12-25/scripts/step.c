#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/personality.h>
static unsigned*hist;
int main(int c,char**v){pid_t p=fork();if(!p){personality(ADDR_NO_RANDOMIZE);ptrace(PTRACE_TRACEME,0,0,0);execv(v[2],v+2);_exit(9);}
 int s;waitpid(p,&s,0);unsigned long lo=0x0,n=0,out=0;hist=calloc(1<<26,4);struct user_regs_struct r;
 while(1){if(ptrace(PTRACE_GETREGS,p,0,&r))break;unsigned long a=r.rip-lo;n++;if(a<(1ul<<26))hist[a]++;else out++;
  if(ptrace(PTRACE_SINGLESTEP,p,0,0))break;if(waitpid(p,&s,0)<0||WIFEXITED(s)||WIFSIGNALED(s))break;}
 FILE*f=fopen(v[1],"w");for(unsigned long i=0;i<(1<<26);i++)if(hist[i])fprintf(f,"%lx %u\n",i,hist[i]);fclose(f);
 fprintf(stderr,"steps %lu outside %lu status %x\n",n,out,s);}
