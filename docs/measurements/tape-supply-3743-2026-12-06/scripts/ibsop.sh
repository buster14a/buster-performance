#!/bin/bash
# ibsop.sh TAG PERIOD REPS HOLDS: op samples (IBS, one op in PERIOD dispatched, kept if it retires) on CPU 3, each
# with the cycles from its dispatch to its retirement and from its completion to its retirement, and for a branch
# whether it was mispredicted: how long after its dispatch a mispredicted branch is resolved. First depth.c's jumps
# (256 blocks; every jump predicted; every jump mispredicted at depths 0, 4 and 8), which say what the measure reads
# for a known lateness; then sqlite3.c's and raddbg_server_main.c's compiles by main's build, REPS compiles a hold,
# HOLDS holds each. The conversions (perf script) run inside the hold, as top2.sh's do.
set -u
tag=$1; period=$2; reps=$3; holds=$4
D=/dev/shm/3743-claude-next
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
KIT=$D/radkit/raddebugger-tape-5b0d5f6
P=~/buster-fast-bench/3743-claude-next/logs/prof-$tag; O=$D/o/$tag; mkdir -p $P $O
lock() { EXCLUSIVE_OWNER=claude-next-3743 EXCLUSIVE_TITLE='tape path: the next architectural improvement (design study)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 ~/buster-fast-bench/exclusive.sh timeout -k 5 280 "$@"; }
record() { # record NAME PERIOD DIR COMMAND...
  local name=$1 per=$2 dir=$3; shift 3
  ( cd $dir && lock bash -c '
      O=$1; P=$2; name=$3; per=$4; shift 4
      busy() { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n 2,4p | tr -s " " | tr "\n" ";"; echo " load $(cut -d" " -f1-3 /proc/loadavg)"; }
      before=$(busy)
      taskset -c 3 perf record -q --raw-samples -e ibs_op/cnt_ctl=1/ -c $per -o $O/$name.data -- "$@" 2>&1 | tail -2
      after=$(busy)
      perf script -i $O/$name.data -F comm,ip,sym,symoff 2>/dev/null | awk "{print \$1, \$2, \$3}" | xz -6 > $P/$name.syms.xz
      perf script -i $O/$name.data -D 2>/dev/null | grep -E "^ibs_op_ctl:|^ibs_op_data:|^ibs_op_data3:" | awk "{print \$1, \$2}" | xz -6 > $P/$name.raw.xz
      echo "ibsop $name -c $per: $(xz -dc $P/$name.syms.xz | wc -l) samples, $(xz -dc $P/$name.raw.xz | grep -c ^ibs_op_ctl) raw"
      echo "   busy $name before: $before"; echo "   busy $name after:  $after"
      rm -f $O/$name.data
  ' _ $O $P $name $per "$@" )
}
echo "== $(date -u +%FT%TZ) $tag period $period reps $reps holds $holds compiler $(sha256sum $D/bin/main-d7083aa6 | cut -c1-16) depth $(sha256sum $D/bin/depth | cut -c1-16)"; cat /proc/loadavg
record depth-cycle-0 100000 $D $D/bin/depth 256 cycle 200000000 0
for k in 0 4 8; do record depth-random-$k 100000 $D $D/bin/depth 256 random 200000000 $k; done
sq=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
cd $KIT/raddebugger/build && source ../../options.sh
rad=(); for a in "${rad_flags[@]}"; do [ "$a" = --tape ] || rad+=("$a"); done; rad+=(../src/raddbg_server/raddbg_server_main.c)
for h in $(seq $holds); do
  record sqlite3-$h $period $SQ bash -c 'reps=$1; C=$2; out=$3; shift 3; for i in $(seq $reps); do $C "$@" -o $out; done' _ $reps $D/bin/main-d7083aa6 $O/a.o --tape "${sq[@]}"
  record server-$h $period $KIT/raddebugger/build bash -c 'reps=$1; C=$2; out=$3; shift 3; for i in $(seq $reps); do $C "$@" -o $out; done' _ $reps $D/bin/main-d7083aa6 $O/b.o --tape "${rad[@]}"
done
rm -rf $O
echo "== $(date -u +%FT%TZ) done $tag"; cat /proc/loadavg
