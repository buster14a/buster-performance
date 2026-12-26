export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, baseline" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; export WHOLE=1
sha256sum bin/counters bin/buster-wf-cc bin/strict lab/events.h
bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 11 1023 "$out" bin/buster-wf-cc > data/main.tsv
bin/counters batch lua33,musl1336,ctest220 9 1023 "$out" bin/strict > data/strict.tsv
bin/counters cold lua33,musl1336,ctest220 7 1023 "$out" bin/buster-wf-cc > data/cold.tsv
wc -l data/{main,strict,cold}.tsv'
