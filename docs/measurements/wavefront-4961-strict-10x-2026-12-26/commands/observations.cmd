export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, observations" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/group bin/wf_bench pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 pads/base-0 pads/base-528 pads/base-1584 pads/base-3232
bin/wf_bench --check-placements pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 ::: pads/base-0 pads/base-528 pads/base-1584 pads/base-3232
COPIES=2 bin/group batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 6 1 "$out" pads/base pads/base 0 528 1584 3232 > data/same.batch.pair
wc -l data/same.batch.pair
sha256sum bin/group bin/wf_bench pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 pads/base-0 pads/base-528 pads/base-1584 pads/base-3232
bin/wf_bench --check-placements pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 ::: pads/base-0 pads/base-528 pads/base-1584 pads/base-3232
COPIES=4 SWAP=1 bin/group batch lua33,ctest220 5 1 "$out" pads/base pads/base 0 528 1584 3232 > data/same.swapped.pair
wc -l data/same.swapped.pair
sha256sum bin/{ioexec,sysio,stsysio}
for run in batch strict cold; do
    a=sysio
    projects=lua33,musl1336,ctest220
    r=9
    if test "$run" = batch; then projects=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk; fi
    if test "$run" = strict; then a=stsysio; fi
    if test "$run" = cold; then r=5; fi
    bin/ioexec "$run" "$projects" "$r" "$out" bin/$a >data/sys.$run 2>data/sys.$run.raw
    NEW_FILES=1 bin/ioexec "$run" "$projects" "$r" "$out" bin/$a >data/sys.new.$run 2>data/sys.new.$run.raw
done
wc -l data/sys.*
WHOLE=1 bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 31 "$out" bin/buster-wf-cc bin/rule bin/edge bin/circuit > data/variants.batch.pmu
wc -l data/variants.batch.pmu
sha256sum -c data/tcc.sha
bin/tcc -B"$PWD/tcc" -v
export EXTRA="-B$PWD/tcc" WHOLE=1
for p in sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk; do
    bin/counters batch "$p" 0 0 "$out" bin/tcc > data/tcc.$p.gate 2>&1 || tail -5 data/tcc.$p.gate
done
bin/counters batch sqlite3,shell,lua33,ctest220 7 31 "$out" bin/tcc >data/tcc.batch
bin/counters cold lua33,ctest220 5 7 "$out" bin/tcc >data/tcc.cold'
