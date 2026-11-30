#!/bin/bash
# #2826 run 1: compile cost of the experiment's policies (one executable, z-exp) against main (z-base), speedtest1's unit
# and Lua's build; then the pass's phase report and a cycles profile of z-exp's +memory compile. Each step one lock hold.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-f6fq0o
export EXCLUSIVE_OWNER=claude-2826-f6fq0o EXCLUSIVE_TITLE="Memory value numbering: compile cost of held-summary policies (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
L=$D/inputs/lua-5.4.8/src
SRCS=$(printf "$L/%s.c " lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua)
ST=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/inputs/speedtest1-unity.c)
LUA=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $SRCS -lm -ldl)
OUT=$D/${OUT:-run1}
mkdir -p $OUT && cd $OUT
for c in z-base z-exp; do chmod +x $D/$c; $D/$c --version > /dev/null || { echo "bad $c"; exit 1; }; done
V=(--variant --tier1-passes=+memory --variant --tier1-memory-policy=32 --variant --tier1-memory-policy=1)
for k in ${ROUNDS:-1 2}; do
  $X timeout -k 5 600 bash -c "(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > st-$k.before; taskset -c 2 $D/z-exp measure-compile --runs 7 ${V[*]} --reference $D/z-base --reference-option --tier1-passes=+memory --reference $D/z-base -- ${ST[*]} > st-$k.txt 2>&1; echo \$? >> st-$k.txt; (cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > st-$k.after"
  $X timeout -k 5 600 bash -c "(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > lua-$k.before; taskset -c 2 $D/z-exp measure-compile --runs 7 ${V[*]} --reference $D/z-base --reference-option --tier1-passes=+memory --reference $D/z-base -- ${LUA[*]} > lua-$k.txt 2>&1; echo \$? >> lua-$k.txt; (cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > lua-$k.after"
done
# The pass's phase report on this host, and a cycles profile of +memory (z-exp, policy 0).
$X timeout -k 5 600 bash -c "cd $OUT; for p in 0 32 1; do BUSTER_MEMORY_POLICY=\$p BUSTER_MEMORY_REPORT=$OUT/report-p\$p.txt taskset -c 2 $D/z-exp --tier1-passes=+memory ${ST[*]} -o /dev/shm/2826-x.o; done; perf record -q -e cycles:u -c 200003 -o $OUT/cycles.data -- bash -c 'for i in 1 2 3 4 5 6 7 8; do taskset -c 2 $D/z-exp --tier1-passes=+memory ${ST[*]} -o /dev/shm/2826-x.o; done' > /dev/null 2>&1; perf script -i $OUT/cycles.data -F ip 2>/dev/null | sort | uniq -c | sort -rn > $OUT/cycles-ips.txt; rm -f /dev/shm/2826-x.o"
echo run1 done > $OUT/done
