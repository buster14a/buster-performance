export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, bounds" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/{exit,nano,readat,touchat,fullat,closeat,freshat}
ulimit -n
export WHOLE=1 NO_FILES=1 SINGLE=1
for run in near small; do
    blank=()
    if test "$run" = small; then
        blank=(env -i WHOLE=1 NO_FILES=1 SINGLE=1 BUSTER_9700X_HELD=1 PATH=/usr/bin:/bin)
    fi
    "${blank[@]}" bin/counters batch lua33,musl1336,ctest220 25 7 "$out" bin/{buster-wf-cc,exit,nano,readat,touchat,closeat,fullat} > data/$run.batch
    "${blank[@]}" bin/counters cold lua33,musl1336,ctest220 15 7 "$out" bin/{buster-wf-cc,exit,nano,readat,touchat,closeat,fullat} > data/$run.cold
done
for mode in batch cold; do
    NEW_FILES=1 bin/counters "$mode" ctest220 31 7 "$out" bin/{buster-wf-cc,exit,freshat} > data/fresh.$mode
done
wc -l data/{near,small,fresh}.{batch,cold}'
