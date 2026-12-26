export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, region-batch" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/group bin/wf_bench pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 pads/region-0 pads/region-528 pads/region-1584 pads/region-3232
bin/wf_bench --check-placements pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 ::: pads/region-0 pads/region-528 pads/region-1584 pads/region-3232
 bin/group batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 1 "$out" pads/base pads/region 0 528 1584 3232 > data/region.batch.pair
wc -l data/region.batch.pair
sha256sum bin/group bin/wf_bench pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 pads/stregion-0 pads/stregion-528 pads/stregion-1584 pads/stregion-3232
bin/wf_bench --check-placements pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 ::: pads/stregion-0 pads/stregion-528 pads/stregion-1584 pads/stregion-3232
 bin/group batch lua33,musl1336,ctest220 5 1 "$out" pads/strict pads/stregion 0 528 1584 3232 > data/stregion.strict.pair
wc -l data/stregion.strict.pair
WHOLE=1  bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 255 "$out" pads/base-0 pads/region-0 > data/region.batch.pmu
wc -l data/region.batch.pmu
WHOLE=1  bin/counters batch lua33,musl1336,ctest220 4 31 "$out" pads/strict-0 pads/stregion-0 > data/stregion.strict.pmu
wc -l data/stregion.strict.pmu

sha256sum bin/{counters,fold} data/region.sites
unset LIST EXTRA NO_FILES SINGLE
for variant in region; do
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
        n=$(awk -v arm="$arm" '\''$1==arm {print $2}'\'' data/region.sites)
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
unset EXTRA
sha256sum bin/counters pads/base-0 pads/drawer-0
WHOLE=1 bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 255 "$out" pads/base-0 pads/drawer-0 >data/drawer.batch.pmu
wc -l data/drawer.batch.pmu

sha256sum bin/counters bin/{buster-wf-cc,exit,nano,justopen,grain,grainexit,oneread,readexit}
for mode in batch cold; do
    env -i WHOLE=1 NO_FILES=1 SINGLE=1 BUSTER_9700X_HELD=1 PATH=/usr/bin:/bin bin/counters "$mode" ctest220 41 7 "$out" bin/{buster-wf-cc,exit,nano,justopen,grain,grainexit,oneread,readexit} >data/lean.$mode
    wc -l data/lean.$mode
done'
