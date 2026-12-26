export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, stages" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/{stage,ststage} lab/stages.h
for mode in batch strict cold; do
  corpora=lua33,musl1336,ctest220
  cmd=batch
  arm=stage
  extra=8
  if test "$mode" = batch; then corpora=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk; fi
  if test "$mode" = strict; then arm=ststage; fi
  if test "$mode" = cold; then cmd=cold; extra=4; fi
  bin/counters "$cmd" "$corpora" "$extra" 1 "$out" bin/$arm > data/$mode.stageout 2> data/$mode.stages
done
for group in 2 3 6; do
  ln -f bin/stage bin/stage$group
  bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 4 1 "$out" bin/stage$group > data/$group.stageout 2> data/$group.stages
done
wc -l data/*.stages'
