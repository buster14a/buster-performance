export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, prefix" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/{counters,window,inset,folio,sleeve,region,ridge,mcregion,mcridge,shelf,mcshelf}
bin/wf_bench --corpora check
for a in mcregion mcridge mcshelf; do
    bin/counters cold lua33,musl1336,ctest220 0 0 "$out" bin/$a >data/$a.mhash 2>data/$a.pages
    wc -l data/$a.pages
done
programs="bin/buster-wf-cc bin/window bin/inset bin/folio bin/sleeve bin/region bin/ridge bin/shelf"
WHOLE=1 bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 5 31 "$out" $programs >data/prefix.batch.pmu
WHOLE=1 bin/counters cold lua33,musl1336,ctest220 6 7 "$out" $programs >data/prefix.cold.pmu
wc -l data/prefix.*.pmu'
