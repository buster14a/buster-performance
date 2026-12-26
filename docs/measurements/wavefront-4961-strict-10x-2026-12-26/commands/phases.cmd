export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, phases" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/{counters,density,stdensity,wf_bench}
bin/wf_bench --corpora check
for mode in batch strict cold; do
    corpora=lua33,musl1336,ctest220
    cmd=batch
    arm=density
    extra=6
    groups="1 2 3 4 5 6 7"
    if test "$mode" = batch; then
        corpora=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
        groups="1 4 5 7"
    elif test "$mode" = strict; then
        arm=stdensity
    else
        cmd=cold; extra=4
    fi
    for g in $groups; do
        ln -f bin/$arm bin/$arm$g
        bin/counters "$cmd" "$corpora" "$extra" 1 "$out" bin/$arm$g >data/phase.$mode.$g.out 2>data/phase.$mode.$g.stages
    done
done
wc -l data/phase.*
sha256sum bin/group bin/wf_bench pads/base-0 pads/base-1584 pads/base-0 pads/base-1584
bin/wf_bench --check-placements pads/base-0 pads/base-1584 ::: pads/base-0 pads/base-1584
SWAP=1 bin/group cold lua33,musl1336,ctest220 3 1 "$out" pads/base pads/base 0 1584 > data/same.cold.pair
wc -l data/same.cold.pair
sha256sum bin/group bin/wf_bench pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232
bin/wf_bench --check-placements pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 ::: pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232
SWAP=1 bin/group batch lua33,musl1336,ctest220 6 1 "$out" pads/strict pads/strict 0 528 1584 3232 > data/same.strict.pair
wc -l data/same.strict.pair
sha256sum bin/{sealed,sealedsys,sealedwork,strict}
LIST=1 bin/counters batch lua33,musl1336,ctest220 0 0 "$out" bin/sealed bin/sealedwork >data/sealed.hashes 2>data/sealed.work
cmp data/sealed.work data/strict.work
bin/ioexec strict lua33,musl1336,ctest220 7 "$out" bin/sealedsys >data/sealed.sys 2>data/sealed.sys.raw
WHOLE=1 bin/counters batch lua33,musl1336,ctest220 7 7 "$out" bin/strict bin/sealed >data/sealed.strict.pmu
wc -l data/sealed.*'
