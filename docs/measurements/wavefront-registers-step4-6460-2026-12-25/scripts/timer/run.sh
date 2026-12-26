#!/bin/bash
# run.sh ROUNDS DUMP NAME=TREE...: times K-RA's parts of each tree
S=/tmp/claude-0/s/038137940478/scratchpad/step4; n=$1; d=$2; shift 2
for a in "$@"; do nm=${a%=*}; t=${a#*=}; [ -n "$t" ] && { python3 -B $S/rt/make.py $t /dev/shm/rt-$nm || exit 1; (cd /dev/shm/rt-$nm; read -ra H <<< "$(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags | tr '\0' ' ')"; clang -std=c17 -O3 "${H[@]}" -fno-strict-aliasing -w -Isrc -Itools/wavefront tools/wavefront/wf_opt_b2_test.c -o build/rt -lm 2>&1 | grep -E "error" -A4 | head -20); }; done
for k in 1 2 3; do for a in "$@"; do nm=${a%=*}; taskset -c ${CPU:-3} /dev/shm/rt-$nm/build/rt $S/../dumps/$d.wfir $n > /dev/shm/rt-$nm/r.$k; done; done
python3 - "$@" <<'P'
import sys
A=[a.split('=')[0] for a in sys.argv[1:]]; R={}
for a in A:
    for k in (1,2,3):
        for l in open('/dev/shm/rt-%s/r.%d'%(a,k)):
            n,c,m=l.split(); R.setdefault(n,{}).setdefault(a,[]).append((int(c),int(m)))
print('%-24s'%'K cycles, least of 3'+''.join('%12s %7s'%(a,'calls') for a in A)+'    diff')
for n in R: print('%-24s'%n+''.join('%12.0f %7d'%(min(x[0] for x in R[n][a])/1e3,R[n][a][0][1]) if a in R[n] else '%12s %7s'%('-','') for a in A)+('%+8.0f'%((min(x[0] for x in R[n][A[-1]])-(min(x[0] for x in R[n][A[0]]) if A[0] in R[n] else 0))/1e3) if A[-1] in R[n] else ''))
P
