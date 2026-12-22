#!/bin/bash
# ct.sh LABEL N COMMAND...: medians of N runs in this container: wall, user and system milliseconds
l=$1; n=$2; shift 2; /usr/bin/python3 -I -c 'import os,sys,time,resource as R,statistics as s
l,n,c=sys.argv[1],int(sys.argv[2]),sys.argv[3:]; W=[];U=[];K=[];bad=0; d=os.open("/dev/null",os.O_WRONLY)
for i in range(n+1):
    a=R.getrusage(R.RUSAGE_CHILDREN); t=time.perf_counter(); p=os.posix_spawnp(c[0],c,os.environ,file_actions=[(os.POSIX_SPAWN_DUP2,d,1),(os.POSIX_SPAWN_DUP2,d,2)]); st=os.waitpid(p,0)[1]; w=time.perf_counter()-t; b=R.getrusage(R.RUSAGE_CHILDREN)
    if i: W.append(w*1e3); U.append((b.ru_utime-a.ru_utime)*1e3); K.append((b.ru_stime-a.ru_stime)*1e3); bad+=st!=0
print("%-34s wall %8.2f ms  user %8.2f  system %7.2f  runs %d failed %d"%(l,s.median(W),s.median(U),s.median(K),n,bad))' "$l" "$n" "$@"
