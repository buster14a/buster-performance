export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, weave-cold" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/group bin/wf_bench pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 pads/weave-0 pads/weave-528 pads/weave-1584 pads/weave-3232
bin/wf_bench --check-placements pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 ::: pads/weave-0 pads/weave-528 pads/weave-1584 pads/weave-3232
 bin/group cold lua33,musl1336,ctest220 5 1 "$out" pads/base pads/weave 0 528 1584 3232 > data/weave.cold.pair
wc -l data/weave.cold.pair
WHOLE=1  bin/counters cold lua33,musl1336,ctest220 4 7 "$out" pads/base-0 pads/weave-0 > data/weave.cold.pmu
wc -l data/weave.cold.pmu
sha256sum -c data/chron.sha
unset LIST EXTRA NO_FILES SINGLE
for mode in cold; do
    case $mode in
        batch) cases="sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk"; m=batch; arm=base;;
        cold) cases="lua33 musl1336 ctest220"; m=cold; arm=base;;
        strict) cases="lua33 musl1336 ctest220"; m=batch; arm=strict;;
    esac
    for p in $cases; do
        if test $p = lnk; then export EXTRA='\''-D__TIME__="12:34:56"'\''; else unset EXTRA; fi
        bin/counters "$m" "$p" 0 0 "$out" bin/buster-wf-cc "bin/ch$arm" >data/seq.$mode.$p.hash 2>"$out/chron.bin"
        awk '\''$1=="files"{if (a && a!=$8) exit 2; a=$8;n++}END{if(n!=2) exit 3}'\'' data/seq.$mode.$p.hash
        zstd -q --single-thread -5 -f "$out/chron.bin" -o "data/seq.$mode.$p.zst"
        echo "$mode $p"
        wc -c "$out/chron.bin" "data/seq.$mode.$p.zst"
    done
done
unset EXTRA'
