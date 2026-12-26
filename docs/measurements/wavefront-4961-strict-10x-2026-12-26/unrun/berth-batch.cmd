export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, berth-batch" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/group bin/wf_bench pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 pads/berth-0 pads/berth-528 pads/berth-1584 pads/berth-3232
bin/wf_bench --check-placements pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 ::: pads/berth-0 pads/berth-528 pads/berth-1584 pads/berth-3232
 bin/group batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 1 "$out" pads/base pads/berth 0 528 1584 3232 > data/berth.batch.pair
wc -l data/berth.batch.pair
sha256sum bin/group bin/wf_bench pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 pads/stberth-0 pads/stberth-528 pads/stberth-1584 pads/stberth-3232
bin/wf_bench --check-placements pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 ::: pads/stberth-0 pads/stberth-528 pads/stberth-1584 pads/stberth-3232
 bin/group batch lua33,musl1336,ctest220 5 1 "$out" pads/strict pads/stberth 0 528 1584 3232 > data/stberth.strict.pair
wc -l data/stberth.strict.pair
WHOLE=1  bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 255 "$out" pads/base-0 pads/berth-0 > data/berth.batch.pmu
wc -l data/berth.batch.pmu
WHOLE=1  bin/counters batch lua33,musl1336,ctest220 4 31 "$out" pads/strict-0 pads/stberth-0 > data/stberth.strict.pmu
wc -l data/stberth.strict.pmu
sha256sum bin/{mcberth,berth,folio,region,weave}
bin/counters cold lua33,musl1336,ctest220 0 0 "$out" bin/mcberth >data/mcberth.mhash 2>data/mcberth.pages
wc -l data/mcberth.pages
UNIT=lvm.c WHOLE=1 bin/counters cold lua33 51 7 "$out" bin/buster-wf-cc bin/folio bin/region bin/weave bin/berth >data/spot.lvm
wc -l data/spot.lvm
sha256sum bin/{counters,fold} data/runtime.sites
unset LIST EXTRA NO_FILES SINGLE
for variant in berth; do
    sha256sum bin/dy"$variant" bin/dyst"$variant"
    : > data/trc.$variant.hash
    for mode in batch strict cold; do
        projects="lua33 musl1336 ctest220"
        actual=batch
        arm="$variant"
        case $mode in
            batch) projects="sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk";;
            strict) arm=st$variant;;
            cold) actual=cold;;
        esac
        n=$(awk -v arm="$arm" '\''$1==arm {print $2}'\'' data/runtime.sites)
        test "$n" -gt 50000
        for p in $projects; do
            processes=1
            if test $mode = cold; then
                case $p in lua33) processes=33;; musl1336) processes=1336;; ctest220) processes=220;; esac
            fi
            if test $p = lnk; then export EXTRA='\''-D__TIME__="12:34:56"'\''; else unset EXTRA; fi
            bin/counters "$actual" "$p" 0 0 "$out" bin/buster-wf-cc "bin/dy$arm" >"$out/hash" 2>"$out/traffic"
            cat "$out/hash" >> data/trc.$variant.hash
            awk '\''$1=="files"{if (a && a!=$8) exit 2; a=$8;n++}END{if(n!=2) exit 3}'\'' "$out/hash"
            bin/fold "$out/traffic" "$n" "$processes" > data/trc.$variant.$mode.$p
        done
    done
    wc -l data/trc.$variant.hash
done
unset EXTRA'
