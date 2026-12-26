export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, inventory" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; {
uname -srm
head -n 7 /proc/cpuinfo
cat /sys/devices/system/cpu/cpu2/cache/index*/size /sys/devices/system/cpu/cpu2/topology/thread_siblings_list
cat /sys/kernel/mm/transparent_hugepage/enabled
cat /sys/devices/system/cpu/online
cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor
perf version
clang --version
pkg-config --cflags freetype2
sha256sum bin/* 
bin/wf_bench --corpora check
} >data/host.txt
for mode in batch cold strict; do
  corpora=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
  ctrl=work
  driver=buster-wf-cc
  if test "$mode" != batch; then corpora=lua33,musl1336,ctest220; fi
  key=$mode
  if test "$mode" = strict; then mode=batch; ctrl=stwork; driver=strict; fi
  LIST=1 bin/sample "$mode" "$corpora" 0 0 "$out" bin/$driver bin/$ctrl > data/$key.hashes 2> data/$key.work
done
bin/sample batch sqlite3 3 1023 "$out" bin/buster-wf-cc > data/pmucheck.tsv
perf stat -x, -e '\''{cycles:u,instructions:u,branches:u,branch-misses:u}'\'' -e faults -- bin/buster-wf-cc -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$PWD/wavefront-inputs/corpus/sqlite" "$PWD/wavefront-inputs/corpus/sqlite/sqlite3.c" -o "$out/sqlite3/sqlite3.o" 2>data/perfcheck.txt
sha256sum "$out/sqlite3/sqlite3.o"
wc -l data/*.work; head -8 data/pmucheck.tsv'
