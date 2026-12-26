export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, drawer-cold" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/group bin/wf_bench pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 pads/drawer-0 pads/drawer-528 pads/drawer-1584 pads/drawer-3232
bin/wf_bench --check-placements pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 ::: pads/drawer-0 pads/drawer-528 pads/drawer-1584 pads/drawer-3232
 bin/group cold lua33,musl1336,ctest220 5 1 "$out" pads/base pads/drawer 0 528 1584 3232 > data/drawer.cold.pair
wc -l data/drawer.cold.pair
WHOLE=1  bin/counters cold lua33,musl1336,ctest220 4 7 "$out" pads/base-0 pads/drawer-0 > data/drawer.cold.pmu
wc -l data/drawer.cold.pmu
'
