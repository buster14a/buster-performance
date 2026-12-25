#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned cnt[1u<<23];
int main(int c,char**v){pid_t p=fork();if(!p){ptrace(PTRACE_TRACEME,0,0,0);execv(v[1],v+1);_exit(127);}int st;waitpid(p,&st,0);unsigned long n=0;struct user_regs_struct r;
while(1){if(ptrace(PTRACE_GETREGS,p,0,&r)==0){unsigned long a=r.rip-0x400000;if(a<(1u<<23))cnt[a]++;n++;}if(ptrace(PTRACE_SINGLESTEP,p,0,0))break;if(waitpid(p,&st,0)<0||WIFEXITED(st)||WIFSIGNALED(st))break;}
for(unsigned i=0;i<(1u<<23);i++)if(cnt[i])printf("%x %u\n",i+0x400000,cnt[i]);fprintf(stderr,"%lu steps\n",n);}
