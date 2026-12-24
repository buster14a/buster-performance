#!/bin/bash
# hold7.sh PAD SQROUNDS RADROUNDS: one hold of the 9700X's lock (call it through exclusive.sh): sqlite3.c and raddbg_main.c with buster-wf-opt builds
# at one placement. A row: corpus, arm, round, exit status, counters, the object's hash with its time masked.
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; H=$PWD; pad=$1; n=${2:-15}; m=${3:-9}; W=/dev/shm/6089-seven; rm -rf $W; mkdir -p $W out; o=$H/out/p$pad.$(date -u +%H%M%S).txt
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; SQ=(-O2 --opt-strict -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C -c $C/sqlite3.c)
RD=(-c -w -O2 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../sys/freetype2 -I../sys/libpng16 -isystem ../clang -isystem ../sys/x86_64-linux-gnu -isystem ../sys ../src/raddbg/raddbg_main.c)
{ echo "# pad $pad $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)"; ps -eo psr,pcpu,etimes,comm --sort=-pcpu | sed -n 2,4p | sed 's/^/# /'; } >> $o
one() { # EVENTS CORPUS ARM ROUND KIND
  local a; if [ $2 = sq ]; then a=("${SQ[@]}"); cd $W; else a=("${RD[@]}"); cd $H/r/build; fi
  perf stat -x, -e $1 -o $W/st taskset -c 2 $W/$3 "${a[@]}" -o $W/a.o > $W/out 2>&1; local s=$?
  echo "$5 $2 $3 $4 $s $(grep -v '^#' $W/st | grep , | cut -d, -f1 | tr '\n' ' ')$(sed -E 's/[0-2][0-9]:[0-5][0-9]:[0-5][0-9]/hh:mm:ss/g' $W/a.o | sha256sum | cut -c1-12)" >> $o; rm -f $W/a.o
}
E1=cycles:u,instructions:u,branch-misses:u,cycles:k
E2=ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,cycles:u
go() { # CORPUS ROUNDS ARM...
  local c=$1 k=$2; shift 2; local arms=("$@") A=$# r i
  for a in "${arms[@]}"; do cp $H/bin/$a-opt-p$pad $W/$a; chmod +x $W/$a; one $E1 $c $a w warm; done
  for ((r=0;r<k;r++)); do for ((i=0;i<A;i++)); do one $E1 $c ${arms[$(( ((r%2 ? A-1-i : i) + r) % A ))]} $r run; done; done
  for ((r=0;r<4;r++)); do for ((i=0;i<A;i++)); do one $E2 $c ${arms[$(( (i + r) % A ))]} $r miss; done; done
}
[ $n -gt 0 ] && go sq $n $ARMS
[ $m -gt 0 ] && go rad $m $RADARMS
echo "# end $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> $o; rm -rf $W; cat $o
