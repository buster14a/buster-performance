#!/bin/bash
# small.sh TAG ROUNDS RUNS VARIANT...: the layout variants on small units, where a compile is mostly its start: an empty
# file, hello.c (stdio.h and one call), and Lua 5.4.8's lapi.c and lvm.c. As lay.sh: a round takes the variants in turn
# (the order rotated a round), each variant and unit in a lock hold of its own: three compiles unmeasured, two rows of
# counters and a row of wall time, RUNS compiles a row, on CPU 3.
# A line of the log: TAG one UNIT ROUND VARIANT ROW event=value(spread%)... and TAG one UNIT ROUND VARIANT T seconds +-
# spread; the object's hash once a variant and unit.
set -u
tag=$1; rounds=$2; runs=$3; shift 3
variants=("$@")
D=/dev/shm/3743-claude-next
S=$D/small
LUA=${LUA:-$HOME/buster-fast-bench/1213-claude/lua-5.4.8/src}
O=$D/o/$tag-small; mkdir -p $O $S/lua
[ -f $S/lua/lvm.c ] || cp $LUA/*.c $LUA/*.h $S/lua/
: > $S/empty.c
printf '#include <stdio.h>\n\nint main(void)\n{\n    printf("hello\\n");\n    return 0;\n}\n' > $S/hello.c
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 240 "$@"; }
units=(empty hello lapi lvm)
A=cycles:u,cycles:k,instructions:u,ex_ret_brn_misp:u,page-faults
B=cycles:u,ic_cache_fill_l2:u,op_cache_hit_miss.op_cache_miss:u,de_op_queue_empty:u,bp_l1_tlb_miss_l2_tlb_miss.all:u
echo "== $(date -u +%FT%TZ) $tag small rounds $rounds runs $runs variants ${variants[*]} units ${units[*]} cpu 3"; cat /proc/loadavg
for v in "${variants[@]}"; do echo "compiler $v $(sha256sum $D/bin/$v | cut -c1-16)"; done
for u in "${units[@]}"; do case $u in empty|hello) f=$S/$u.c;; *) f=$S/lua/$u.c;; esac; echo "unit $u $(wc -c < $f) bytes $(sha256sum $f | cut -c1-16)"; done
n=${#variants[@]}
for r in $(seq $rounds); do
  for u in "${units[@]}"; do
    case $u in empty|hello) dir=$S;; *) dir=$S/lua;; esac
    for k in $(seq 0 $((n - 1))); do
      v=${variants[$(((k + r) % n))]}
      ( cd $dir && lock bash -c '
        tag=$1; name=$2; r=$3; v=$4; runs=$5; C=$6; out=$7; A=$8; B=$9; shift 9
        busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
        before=$(busy)
        for i in 1 2 3; do taskset -c 3 $C "$@" -o $out; done
        [ $r = 1 ] && echo "$tag one $name object $v $(sha256sum $out | cut -c1-16) $(strings -a $out | grep -m1 "buster tape")"
        for g in A B; do
          case $g in A) ev=$A;; B) ev=$B;; esac
          echo "$tag one $name $r $v $g $(taskset -c 3 perf stat -x, -e $ev -r $runs $C "$@" -o $out 2>&1 | awk -F, "{printf \"%s=%s(%s) \", \$3, \$1, \$4}")"
        done
        echo "$tag one $name $r $v T $(taskset -c 3 perf stat -e task-clock:u -r $runs $C "$@" -o $out 2>&1 | grep "elapsed" | awk "{print \$1, \$2, \$3, \$4, \$5, \$6, \$7}")"
        echo "   busy $r $v before: $before"; echo "   busy $r $v after:  $(busy)"
        ' _ "$tag" "$u" "$r" "$v" "$runs" "$D/bin/$v" "$O/$v-$u.o" "$A" "$B" --tape -c $u.c )
    done
  done
done
rm -rf $O
echo "== $(date -u +%FT%TZ) done $tag small"; cat /proc/loadavg
