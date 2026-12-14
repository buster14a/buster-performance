#!/bin/bash
# lay.sh TAG MODE ROUNDS RUNS UNIT VARIANT...: the layout variants of the tape unit beside each other. A round takes the
# variants in turn (the order rotated a round), each in a lock hold of its own: three compiles unmeasured, then four
# rows of five counters, RUNS compiles a row. MODE: one (CPU 3), pipe1 (--tape-pipe on CPUs 3 and 11, one core's two
# threads), pipe2 (--tape-pipe on CPUs 3 and 4, two cores). UNIT: sqlite3 or a RAD unit's path under src (without .c).
# A line of the log: TAG MODE UNIT ROUND VARIANT ROW event=value(spread%)...; the object's hash once a variant.
set -u
tag=$1; mode=$2; rounds=$3; runs=$4; unit=$5; shift 5
variants=("$@")
D=/dev/shm/3743-claude-next
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
KIT=$D/radkit/raddebugger-tape-5b0d5f6
O=$D/o/$tag-$mode; mkdir -p $O
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 240 "$@"; }
sq=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
cd $KIT/raddebugger/build && source ../../options.sh
if [ "$unit" = sqlite3 ]; then dir=$SQ; args=("${sq[@]}"); else dir=$KIT/raddebugger/build; args=(); for a in "${rad_flags[@]}"; do [ "$a" = --tape ] || args+=("$a"); done; args+=(../src/$unit.c); fi
case $mode in one) cpus=3; path=--tape;; pipe1) cpus=3,11; path=--tape-pipe;; pipe2) cpus=3,4; path=--tape-pipe;; *) echo "mode?"; exit 1;; esac
name=$(basename $unit)
A=duration_time,cycles:u,instructions:u,ex_ret_brn_misp:u,op_cache_hit_miss.op_cache_miss:u,ic_cache_fill_l2:u
B=cycles:u,de_op_queue_empty:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_src_op_disp.x86_decoder:u,ex_ret_brn_tkn:u
C=cycles:u,cycles:k,cpu/event=0x1a0,umask=0x1,cmask=0x8,name=starved_cycles/u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.all_op_cache_accesses:u
E=cycles:u,bp_l2_btb_correct:u,ex_ret_uncond_brnch_instr:u,de_no_dispatch_per_slot.backend_stalls:u,bp_de_redirect:u
echo "== $(date -u +%FT%TZ) $tag $mode $name rounds $rounds runs $runs variants ${variants[*]} cpus $cpus"; cat /proc/loadavg
for v in "${variants[@]}"; do echo "compiler $v $(sha256sum $D/bin/$v | cut -c1-16)"; done
n=${#variants[@]}
for r in $(seq $rounds); do
  for k in $(seq 0 $((n - 1))); do
    v=${variants[$(((k + r) % n))]}
    ( cd $dir && lock bash -c '
      tag=$1; mode=$2; name=$3; r=$4; v=$5; runs=$6; cpus=$7; C=$8; out=$9; shift 9
      A=$1; B=$2; Cg=$3; E=$4; shift 4
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      for i in 1 2 3; do taskset -c $cpus $C "$@" -o $out; done
      [ $r = 1 ] && echo "$tag $mode $name object $v $(sha256sum $out | cut -c1-16) $(strings -a $out | grep -m1 "buster tape")"
      for g in A B C E; do
        case $g in A) ev=$A;; B) ev=$B;; C) ev=$Cg;; E) ev=$E;; esac
        echo "$tag $mode $name $r $v $g $(taskset -c $cpus perf stat -x, -e $ev -r $runs $C "$@" -o $out 2>&1 | awk -F, "{printf \"%s=%s(%s) \", \$3, \$1, \$4}")"
      done
      echo "   busy $r $v before: $before"; echo "   busy $r $v after:  $(busy)"
      ' _ "$tag" "$mode" "$name" "$r" "$v" "$runs" "$cpus" "$D/bin/$v" "$O/$v.o" "$A" "$B" "$C" "$E" $path "${args[@]}" )
  done
done
rm -rf $O
echo "== $(date -u +%FT%TZ) done $tag $mode $name"; cat /proc/loadavg
