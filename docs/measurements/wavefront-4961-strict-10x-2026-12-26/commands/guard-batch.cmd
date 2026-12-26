export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, guard-batch" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/pair bin/wf_bench pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 pads/guard-0 pads/guard-528 pads/guard-1584 pads/guard-3232
bin/wf_bench --check-placements pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 ::: pads/guard-0 pads/guard-528 pads/guard-1584 pads/guard-3232
 bin/pair batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 1 "$out" pads/base pads/guard 0 528 1584 3232 > data/guard.batch.pair
wc -l data/guard.batch.pair
sha256sum bin/pair bin/wf_bench pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 pads/stguard-0 pads/stguard-528 pads/stguard-1584 pads/stguard-3232
bin/wf_bench --check-placements pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 ::: pads/stguard-0 pads/stguard-528 pads/stguard-1584 pads/stguard-3232
 bin/pair batch lua33,musl1336,ctest220 5 1 "$out" pads/strict pads/stguard 0 528 1584 3232 > data/stguard.strict.pair
wc -l data/stguard.strict.pair
WHOLE=1  bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 255 "$out" pads/base-0 pads/guard-0 > data/guard.batch.pmu
wc -l data/guard.batch.pmu
WHOLE=1  bin/counters batch lua33,musl1336,ctest220 4 31 "$out" pads/strict-0 pads/stguard-0 > data/stguard.strict.pmu
wc -l data/stguard.strict.pmu
'
