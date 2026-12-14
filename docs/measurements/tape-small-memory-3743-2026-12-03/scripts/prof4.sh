#!/usr/bin/env bash
# sqlite3.c and RAD's five units at main: counts, and user cycles by symbol; faults of metagen by symbol.
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD
C=$W/main/build/compiler
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
kit=$W/raddebugger-tape-5b0d5f6
source $kit/options.sh
mkdir -p prof4
ev=cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults,task-clock
{
cd $CORP/sqlite
sq=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 100003 -o /dev/shm/tcky-u.data -- bash -c 'for i in $(seq 100); do "$@" -o /dev/shm/tcky.o; done' _ $C "${sq[@]}"
perf report -i /dev/shm/tcky-u.data --comm compiler --no-children --sort symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -80 > $W/prof4/sqlite-user.txt
cd $kit/raddebugger/build
for u in "${rad_units[@]}"; do
  n=$(basename $u)
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -r 10 -e $ev -x, -o $W/prof4/$n.stat $C "${rad_flags[@]}" ../src/$u.c -o /dev/shm/tcky.o > /dev/null 2>&1
  printf '%-22s %s %s\n' "$n" "$(grep -v '^#' $W/prof4/$n.stat | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')" "$(readelf -p .comment /dev/shm/tcky.o | grep -o 'buster.*')"
done
for u in raddbg/raddbg_main metagen/metagen_main; do
  n=$(basename $u)
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 100003 -o /dev/shm/tcky-u.data -- bash -c 'for i in $(seq 20); do "$@" -o /dev/shm/tcky.o; done' _ $C "${rad_flags[@]}" ../src/$u.c
  perf report -i /dev/shm/tcky-u.data --comm compiler --no-children --sort symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -80 > $W/prof4/$n-user.txt
done
~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e page-faults -c 1 -d -o /dev/shm/tcky-f.data -- $C "${rad_flags[@]}" ../src/metagen/metagen_main.c -o /dev/shm/tcky.o
perf report -i /dev/shm/tcky-f.data --no-children --sort symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > $W/prof4/metagen-faults.txt
rm -f /dev/shm/tcky-u.data /dev/shm/tcky-f.data /dev/shm/tcky.o
echo done
} > $W/prof4.log 2>&1
