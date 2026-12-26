export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, ledger-batch" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/group bin/wf_bench pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 pads/ledger-0 pads/ledger-528 pads/ledger-1584 pads/ledger-3232
bin/wf_bench --check-placements pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 ::: pads/ledger-0 pads/ledger-528 pads/ledger-1584 pads/ledger-3232
 bin/group batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 1 "$out" pads/base pads/ledger 0 528 1584 3232 > data/ledger.batch.pair
wc -l data/ledger.batch.pair
sha256sum bin/group bin/wf_bench pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 pads/stledger-0 pads/stledger-528 pads/stledger-1584 pads/stledger-3232
bin/wf_bench --check-placements pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 ::: pads/stledger-0 pads/stledger-528 pads/stledger-1584 pads/stledger-3232
 bin/group batch lua33,musl1336,ctest220 5 1 "$out" pads/strict pads/stledger 0 528 1584 3232 > data/stledger.strict.pair
wc -l data/stledger.strict.pair
WHOLE=1  bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 255 "$out" pads/base-0 pads/ledger-0 > data/ledger.batch.pmu
wc -l data/ledger.batch.pmu
WHOLE=1  bin/counters batch lua33,musl1336,ctest220 4 31 "$out" pads/strict-0 pads/stledger-0 > data/stledger.strict.pmu
wc -l data/stledger.strict.pmu

sha256sum bin/{rates2,strates2}
for mode in batch strict cold; do
    a=rates2
    m=$mode
    projects=lua33,musl1336,ctest220
    if test "$mode" = batch; then projects=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk; fi
    if test "$mode" = strict; then a=strates2; m=batch; fi
    bin/counters "$m" "$projects" 0 0 "$out" bin/$a >data/$mode.ratehash 2>data/$mode.rate
    wc -l data/$mode.rate
done

sha256sum bin/{counters,fold} data/nsites
unset LIST EXTRA NO_FILES SINGLE
for variant in ledger rank; do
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
        n=$(awk -v arm="$arm" '\''$1==arm {print $2}'\'' data/nsites)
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
sha256sum bin/counters pads/strict-0 pads/stcircuit-0
WHOLE=1 bin/counters batch lua33,musl1336,ctest220 4 31 "$out" pads/strict-0 pads/stcircuit-0 >data/stcircuit.strict.pmu
wc -l data/stcircuit.strict.pmu
'
