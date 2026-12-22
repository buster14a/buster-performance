# usage: pair.sh W SET : one lock grant a corpus, 4 fresh copies an arm, main and head interleaved
set -eu; W=$1; set=$2; I=$W/inputs; T=/dev/shm/5825-claude; . $W/corp.sh; mkdir -p $W/out $T/{sql,lua,musl,ct,rad}
export EXCLUSIVE_OWNER=claude-5825 EXCLUSIVE_TITLE="Remove Wavefront's --hdr-cache (#5825): paired timing" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5825
cell() { n=$1; reps=$2; bytes=$3; cwd=$4; shift 4; o=$W/out/$n-s$set
  $HOME/buster-fast-bench/exclusive.sh bash -c 'o=$1; shift; { cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > $o.before; rc=0; timeout -k 5 110 "$@" > $o.txt || rc=$?; { cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > $o.after; exit $rc' _ $o \
    $W/bin/wf_bench --cpu 2 --reps $reps --repeat 2 --sibling-max 2 --bytes $bytes -C $cwd --copies 4 --copy-dir $T --raw $o.raw --pair -- main $W/bin/base "$@" ::: head $W/bin/head "$@" 2> $o.err; echo "$n rc=$?"; }
printf '#include <stdio.h>\nint main(void) { printf("hello\\n"); return 0; }\n' > $T/hello.c
cell lua33 15 0 $T/lua "${luaf[@]}" "${lua_files[@]}"
cell musl1336 11 0 $T/musl "${muslf[@]}" "${musl_files[@]}"
cell ctest220 15 0 $T/ct -w -c "${ct_files[@]}"
cell sqlite3 31 9507037 $T/sql "${sqf[@]}" $corpus/sqlite/sqlite3.c -o $T/sql/s.o
cell raddbg 21 0 $rb "${radf[@]}" ../src/raddbg/raddbg_main.c -o $T/rad/raddbg.o
cell radbin 21 0 $rb "${radf[@]}" ../src/radbin/radbin_main.c -o $T/rad/radbin.o
cell lnk 21 0 $rb "${radf[@]}" ../src/linker/lnk.c -o $T/rad/lnk.o
cell hello 101 0 $T/sql -w -c $T/hello.c -o $T/sql/h.o
