#!/bin/bash
# #5002: routing phi-free chain functions through the CFG consumer (BUSTER_TIER1_NO_CHAIN=1) against main's
# straight-line interval consumer, one Release binary (3857788a plus the env toggle).
set -u
D=~/buster-fast-bench/5002-claude
cd $D
export EXCLUSIVE_OWNER=claude-5002 EXCLUSIVE_TITLE="GitHub issue #5002" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5002
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check || exit 1
mkdir -p inputs out
if [ ! -f inputs/speedtest1.c ]; then
  curl -fsSL https://raw.githubusercontent.com/sqlite/sqlite/ccc132c5be20ab5c755c97a08d06b1b592fef330/test/speedtest1.c -o inputs/speedtest1.c
fi
printf '%s  %s\n' b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675 inputs/speedtest1.c | sha256sum --check || exit 1
if [ ! -d inputs/lua-5.4.8 ]; then
  cp ~/buster-fast-bench/4356-claude/lua/lua-5.4.8.tar.gz inputs/
  printf '%s  %s\n' 4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae inputs/lua-5.4.8.tar.gz | sha256sum --check || exit 1
  tar -xzf inputs/lua-5.4.8.tar.gz -C inputs
fi
C=$D/buster/build/compiler
sha256sum $C > out/compiler.sha256
# Compile time: sqlite3.c by --tier1, one lane, pinned, 15 alternating pairs, user counters.
cat > out/compile.sh <<'EOS'
#!/bin/bash
C=$1; sqlite=$2; o=$3
for i in $(seq 1 15); do
  for arm in main nochain; do
    if [ $arm = nochain ]; then export BUSTER_TIER1_NO_CHAIN=1; else unset BUSTER_TIER1_NO_CHAIN; fi
    r=$(taskset -c 2 perf stat -x, -e cycles:u,instructions:u,task-clock -- $C --tier1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE --lanes 1 -c $sqlite/sqlite3.c -o $o/sqlite3-$arm.o 2>&1 >/dev/null | awk -F, '{printf "%s\t", $1}')
    printf 'compile\t%s\t%s\t%s\n' $i $arm "$r"
  done
done
EOS
chmod +x out/compile.sh
{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; } > out/before-compile.txt
$X bash -c "{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; } > out/inside-compile.txt; out/compile.sh $C $sqlite $D/out" > out/compile.tsv 2> out/compile.err
size out/sqlite3-main.o out/sqlite3-nochain.o > out/sizes.txt 2>&1
for arm in main nochain; do
  if [ $arm = nochain ]; then export BUSTER_TIER1_NO_CHAIN=1; else unset BUSTER_TIER1_NO_CHAIN; fi
  rm -rf $D/work-$arm; mkdir -p $D/work-$arm
  $X bash -c "{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; } > out/inside-programs-$arm.txt; unset CPATH C_INCLUDE_PATH; timeout -k 5 600 taskset -c 2 $C measure-tier1-programs --check-code-size --runs 11 --clang clang --sqlite $sqlite --speedtest $D/inputs --lua $D/inputs/lua-5.4.8/src --scripts $D/lua --directory $D/work-$arm" > out/programs-$arm.txt 2>&1
  echo "programs $arm exit $?" >> out/status.txt
done
unset BUSTER_TIER1_NO_CHAIN
echo done >> out/status.txt
