#define _GNU_SOURCE
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
extern char**environ;
static double run(char**a){struct timespec s,e;pid_t p;int st;clock_gettime(CLOCK_MONOTONIC,&s);posix_spawn(&p,a[0],0,0,a,environ);waitpid(p,&st,0);clock_gettime(CLOCK_MONOTONIC,&e);if(st){fprintf(stderr,"exit %d\n",st);exit(1);}return (e.tv_sec-s.tv_sec)*1e3+(e.tv_nsec-s.tv_nsec)/1e6;}
static int c(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return x<y?-1:x>y;}
// pair KIND ROUNDS: main and head, order drawn each round
int main(int n,char**v){int R=atoi(v[2]);static double t[2][20000],q[20000];char line[4096];srand(7);for(int r=-3;r<R;r++){int f=rand()&1;for(int k=0;k<2;k++){int w=k^f;snprintf(line,sizeof line,"./ld%s-%s %s -static --startup-applies-irelative -o /dev/shm/zj-%s crt1.o crti.o crtbeginT.o %s/native.o %s/u_executable_benchmark.c.o %s/u_floors_benchmark.c.o %s/u_foreign_benchmark.c.o %s/u_import_benchmark.c.o %s/u_lane_benchmark.c.o %s/u_link_benchmark.c.o %s/u_main.c.o %s/u_main_unit_dynamic.c.o %s/u_main_unit_link.c.o --start-group libm-2.39.a libmvec.a libgcc.a libgcc_eh.a libc.a --end-group crtend.o crtn.o",v[3],w?"head":"main",getenv("LANES")?getenv("LANES"):"",w?"head":"main",v[1],v[1],v[1],v[1],v[1],v[1],v[1],v[1],v[1],v[1]);char*a[64];int m=0;for(char*p=strtok(line," ");p;p=strtok(0," "))a[m++]=p;a[m]=0;double d=run(a);if(r>=0)t[w][r]=d;}if(r>=0)q[r]=t[1][r]/t[0][r];}
 qsort(q,R,8,c);qsort(t[0],R,8,c);qsort(t[1],R,8,c);printf("%s: %d pairs, main %.3f ms, head %.3f ms, median ratio %.4f (95%% %.4f to %.4f)\n",v[1],R,t[0][R/2],t[1][R/2],q[R/2],q[(int)(R/2-0.98*__builtin_sqrt(R))],q[(int)(R/2+0.98*__builtin_sqrt(R))]);}
