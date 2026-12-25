#!/bin/bash
# hold-set.sh ROUNDS OUT SCRIPT:ARM,ARM,... ...: Lua scripts, each for its own arms, at three placements, on CPU 2, in one hold
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); rounds=$1; o=$D/out/$2; shift 2; W=/dev/shm/5620m; rm -rf $W; mkdir -p $W $D/out; cp $D/mix/* $W/
echo "# rounds $rounds $* $(date -u +%FT%TZ)" >> $o
for ((r = 0; r <= rounds; r += 1)); do for p in 0 16 32; do for set in "$@"; do s=${set%%:*}; IFS=, read -ra arms <<< "${set#*:}"; A=${#arms[@]}; for ((i = 0; i < A; i += 1)); do a=${arms[$(( ((r % 2 ? A - 1 - i : i) + r) % A ))]}
    (cd "$D/lua" && perf stat -x, -e ${EV:-cycles:u,cycles:k,instructions:u,branch-misses:u} -o $W/s taskset -c 2 $W/$a.$p $s.lua > $W/t 2>&1); e=$?
    echo "lua.$s $a $r $e $(grep -E '^[0-9]' $W/s | cut -d, -f1 | tr '\n' ' ')$(md5sum < $W/t | cut -c1-8) $p" >> $o
done; done; done; done; echo "# end" >> $o; rm -rf $W
