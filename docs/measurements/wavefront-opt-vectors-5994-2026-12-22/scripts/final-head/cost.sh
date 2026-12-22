#!/bin/bash
# cost.sh JOB:ROUNDS...: one hold. Four copies of each driver, in rotated order that turns round each time; every status checked.
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; H=$PWD; D=/dev/shm/5994cost; mkdir -p $D
arms=(base-1 head-1 base-2 head-2 base-3 head-3 base-4 head-4); n=${#arms[@]}
for a in "${arms[@]}"; do cp opt-${a%-*} $D/opt-$a; chmod +x $D/opt-$a; done
for spec in "$@"; do j=${spec%:*}; rounds=${spec#*:}; source ./one.sh $j; cd $W || exit 1
  for a in "${arms[@]}"; do $D/opt-$a "${J[@]}" -o $D/$a.o || exit 1; echo "hash $j ${a%-*} $(sha256sum < $D/$a.o | cut -c1-16)"; rm $D/$a.o; done
  for ((r=0;r<rounds;r++)); do for ((i=0;i<n;i++)); do a=${arms[$(( ((r%2 ? n-1-i : i) + r) % n ))]}
    perf stat -x, -e cycles:u,instructions:u,branch-misses:u,cycles:k,duration_time -o $D/st taskset -c 2 $D/opt-$a "${J[@]}" -o $D/$a.o 2> $D/err; s=$?
    echo "$j $a $s $(grep -E 'cycles|instr|branch|duration' $D/st | cut -d, -f1 | tr '\n' ' ')"; rm -f $D/$a.o
  done; done; cd $H; done
rm -r $D
