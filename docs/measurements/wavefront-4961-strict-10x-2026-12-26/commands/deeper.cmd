export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, deeper" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/{detail,uncore,buster-wf-cc,strict}
for d in /sys/bus/event_source/devices/amd_umc_*; do
    echo "$d"
    cat "$d"/{type,cpumask}
    grep -H . "$d"/format/*
done
export WHOLE=1
bin/detail batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 11 261120 "$out" bin/buster-wf-cc > data/detail.batch
bin/detail batch lua33,musl1336,ctest220 9 261120 "$out" bin/strict > data/detail.strict
bin/detail cold lua33,musl1336,ctest220 7 261120 "$out" bin/buster-wf-cc > data/detail.cold
bin/uncore batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 19 "$out" bin/buster-wf-cc 1 > data/umc.batch
bin/uncore strict lua33,musl1336,ctest220 15 "$out" bin/strict 0 > data/umc.strict
bin/uncore cold lua33,musl1336,ctest220 11 "$out" bin/buster-wf-cc 0 > data/umc.cold
wc -l data/{umc,detail}.*'
