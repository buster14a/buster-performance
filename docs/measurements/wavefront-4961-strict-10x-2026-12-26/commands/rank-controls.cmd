export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, rank-controls" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/pair bin/wf_bench pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 pads/strank-0 pads/strank-528 pads/strank-1584 pads/strank-3232
bin/wf_bench --check-placements pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 ::: pads/strank-0 pads/strank-528 pads/strank-1584 pads/strank-3232
 bin/pair batch lua33,musl1336,ctest220 6 1 "$out" pads/strict pads/strank 0 528 1584 3232 > data/strank.strict.pair
wc -l data/strank.strict.pair
WHOLE=1  bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 1023 "$out" pads/base-0 pads/rank-0 > data/rank.batch.pmu
wc -l data/rank.batch.pmu
WHOLE=1  bin/counters batch lua33,musl1336,ctest220 5 255 "$out" pads/strict-0 pads/strank-0 > data/strank.strict.pmu
wc -l data/strank.strict.pmu
'
