#!/bin/bash
# #5003: main (base) against the branch (head), Release, 9700X, CPU 2. Objects must match; then compile time.
set -u
D=~/buster-fast-bench/5003-claude
cd $D
export EXCLUSIVE_OWNER=claude-5003 EXCLUSIVE_TITLE="GitHub issue #5003" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5144
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check > out/sqlite.sha256 || exit 1
mkdir -p out/objects
cat > out/pairs.sh <<'EOS'
#!/bin/bash
# pairs.sh MODE D SQLITE: 15 rounds of both arms, the order alternating, pinned to CPU 2; perf's user counters.
mode=$1; D=$2; sqlite=$3
case $mode in
  full) flags="--no-tape --lanes 1 -c" ;;
  tape) flags="-c" ;;
esac
for i in $(seq 1 15); do
  if [ $((i % 2)) -eq 1 ]; then arms="base head"; else arms="head base"; fi
  for arm in $arms; do
    r=$(taskset -c 2 perf stat -x, -e cycles:u,instructions:u,task-clock -- $D/$arm/build/compiler $flags $sqlite/sqlite3.c -o $D/out/objects/sqlite3-$mode-$arm.o 2>&1 >/dev/null | awk -F, '{printf "%s\t", $1}')
    printf '%s\t%s\t%s\t%s\n' $mode $i $arm "$r"
  done
done
EOS
chmod +x out/pairs.sh
for mode in full tape; do
  { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; } > out/before-$mode.txt
  $X bash -c "{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; } > out/inside-$mode.txt; timeout 900 out/pairs.sh $mode $D $sqlite" > out/pairs-$mode.tsv 2> out/pairs-$mode.err
  echo "pairs $mode exit $?" >> out/status.txt
  cmp out/objects/sqlite3-$mode-base.o out/objects/sqlite3-$mode-head.o >> out/status.txt 2>&1 && echo "objects $mode identical" >> out/status.txt
done
for arm in base head; do
  $X bash -c "{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; } > out/inside-backend-$arm.txt; timeout 900 taskset -c 2 $D/$arm/build/compiler benchmark-backend" > out/backend-$arm.txt 2>&1
  echo "backend $arm exit $?" >> out/status.txt
done
echo measure-done >> out/status.txt
