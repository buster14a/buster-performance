#!/bin/bash
# cnt.sh DIR OUT ROUNDS ARM=BINARY...: one hold: counters of sqlite3.c, Lua's 33 files and lnk.c with buster-wf-opt -O2; needs a sweep's inputs in DIR
export LC_ALL=C; D=$1; O=$2; N=$3; shift 3; I=$D/wavefront-inputs; W=/dev/shm/6089-cnt; rm -rf $W; mkdir -p $W; : > $O
SQ=(-O2 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I/corpus/sqlite $I/corpus/sqlite/sqlite3.c -o $W/sq.o)
LU=(-O2 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c); for f in $I/lua/src/*.c; do case $f in */luac.c) ;; *) LU+=($f);; esac; done
arms=(); for a in "$@"; do cp ${a#*=} $W/${a%%=*}; chmod +x $W/${a%%=*}; arms+=(${a%%=*}); done; A=${#arms[@]}
E1=cycles:u,instructions:u,branch-misses:u,cycles:k,instructions:k
E2=ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,ls_dmnd_fills_from_sys.all:u,cycles:u
one() { cd $W; local a; [ $2 = sq ] && a=("${SQ[@]}") || a=("${LU[@]}"); perf stat -x, -e $1 -o $W/st taskset -c 2 $W/$3 "${a[@]}" > $W/out 2>&1; local s=$?; echo "$5 $2 $3 $4 $s $(grep -v '^#' $W/st | grep , | cut -d, -f1 | tr '\n' ' ')" >> $O; }
for c in sq lu; do
  for a in ${arms[@]}; do one $E1 $c $a w warm; done
  for ((r=0;r<N;r++)); do for ((i=0;i<A;i++)); do one $E1 $c ${arms[$(( ((r%2 ? A-1-i : i) + r) % A ))]} $r run; done; done
  for ((r=0;r<6;r++)); do for ((i=0;i<A;i++)); do one $E2 $c ${arms[$(( (i + r) % A ))]} $r miss; done; done
done
rm -rf $W
