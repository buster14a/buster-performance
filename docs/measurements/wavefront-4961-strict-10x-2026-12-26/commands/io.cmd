export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, io" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; for i in 1 2; do
  LIST=1 bin/counters batch lnk 0 0 "$out" bin/buster-wf-cc > data/live$i
  cp "$out"/lnk/lnk.o "$out/live$i"
  EXTRA='\''-D__TIME__="12:34:56"'\'' LIST=1 bin/counters batch lnk 0 0 "$out" bin/buster-wf-cc bin/work > data/fixed$i 2> data/fixed$i.work
  cp "$out"/lnk/lnk.o "$out/fixed$i"
done
cmp "$out/fixed1" "$out/fixed2"
for i in 1 2; do
  cmp -l "$out/fixed$i" "$out/live$i" >data/delta$i || test $? = 1
  strings -a -t d "$out/live$i" | grep -E '\''[[:space:]][0-9][0-9]:[0-9][0-9]:[0-9][0-9]$'\'' > data/time$i
done
export WHOLE=1 NO_FILES=1 SINGLE=1
sha256sum bin/{nothing,sources,replace,rewrite} lab/calibrate.c
bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 17 7 "$out" bin/buster-wf-cc bin/nothing bin/sources bin/replace bin/rewrite > data/io.batch
bin/counters cold lua33,musl1336,ctest220 11 7 "$out" bin/buster-wf-cc bin/nothing bin/sources bin/replace bin/rewrite > data/io.cold
wc -l data/io.*'
