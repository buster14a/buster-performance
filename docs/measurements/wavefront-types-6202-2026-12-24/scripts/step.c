// step OUT PROG ARGS...: single-steps PROG and writes how often each address below 64 MiB ran.
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <sys/personality.h>
int main(int argc,char**argv){
  uint32_t*n=calloc(1u<<26,4); pid_t p=fork();
  if(!p){personality(ADDR_NO_RANDOMIZE);ptrace(PTRACE_TRACEME,0,0,0);execv(argv[2],argv+2);_exit(127);}
  int s;waitpid(p,&s,0);uint64_t tot=0;
  while(!WIFEXITED(s)&&!WIFSIGNALED(s)){struct user_regs_struct r;ptrace(PTRACE_GETREGS,p,0,&r);if(r.rip<(1u<<26))n[r.rip]++;tot++;
    int g=WSTOPSIG(s);if(ptrace(PTRACE_SINGLESTEP,p,0,g==SIGTRAP?0:g))break;if(waitpid(p,&s,0)<0)break;}
  FILE*f=fopen(argv[1],"w");for(uint32_t i=0;i<1u<<26;i++)if(n[i])fprintf(f,"%x %u\n",i,n[i]);fclose(f);
  fprintf(stderr,"steps %lu exit %d\n",tot,WIFEXITED(s)?WEXITSTATUS(s):-1);return 0;}
