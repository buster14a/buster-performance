#include <stdio.h>
#include <string.h>
#include <x86intrin.h>
#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <time.h>
long l_syscall0(long),l_syscall3(long),l_syscall6(long),l_get_tp(long),l_lock(long);
int main(void){ struct perf_event_attr a={0}; a.type=PERF_TYPE_HARDWARE;a.size=sizeof a;a.config=PERF_COUNT_HW_CPU_CYCLES; int fd=(int)syscall(SYS_perf_event_open,&a,0,-1,-1,0);
 if(fd<0){a.exclude_kernel=1; fd=(int)syscall(SYS_perf_event_open,&a,0,-1,-1,0); printf("user cycles only\n");}
 struct {const char*n; long(*f)(long); long c;} t[]={{"syscall0",l_syscall0,300000},{"syscall3",l_syscall3,300000},{"syscall6",l_syscall6,300000},{"get_tp",l_get_tp,20000000},{"lock+unlock",l_lock,5000000}};
 for(int i=0;i<5;i++){ double best=1e18,ns=1e18; for(int r=0;r<9;r++){ long long c0=0,c1=0; struct timespec x,y; clock_gettime(CLOCK_MONOTONIC,&x); if(fd>=0) read(fd,&c0,8); volatile long k=t[i].f(t[i].c);(void)k; if(fd>=0) read(fd,&c1,8); clock_gettime(CLOCK_MONOTONIC,&y); double c=(double)(c1-c0)/t[i].c; if(c<best)best=c; double z=((y.tv_sec-x.tv_sec)*1e9+(y.tv_nsec-x.tv_nsec))/t[i].c; if(z<ns)ns=z;} printf("%-12s %8.2f cycles %8.2f ns\n",t[i].n,best,ns);} return 0;}
