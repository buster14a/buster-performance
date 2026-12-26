export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, weave-batch" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/group bin/wf_bench pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 pads/weave-0 pads/weave-528 pads/weave-1584 pads/weave-3232
bin/wf_bench --check-placements pads/base-0 pads/base-528 pads/base-1584 pads/base-3232 ::: pads/weave-0 pads/weave-528 pads/weave-1584 pads/weave-3232
 bin/group batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 1 "$out" pads/base pads/weave 0 528 1584 3232 > data/weave.batch.pair
wc -l data/weave.batch.pair
sha256sum bin/group bin/wf_bench pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 pads/stweave-0 pads/stweave-528 pads/stweave-1584 pads/stweave-3232
bin/wf_bench --check-placements pads/strict-0 pads/strict-528 pads/strict-1584 pads/strict-3232 ::: pads/stweave-0 pads/stweave-528 pads/stweave-1584 pads/stweave-3232
 bin/group batch lua33,musl1336,ctest220 5 1 "$out" pads/strict pads/stweave 0 528 1584 3232 > data/stweave.strict.pair
wc -l data/stweave.strict.pair
WHOLE=1  bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 7 255 "$out" pads/base-0 pads/weave-0 > data/weave.batch.pmu
wc -l data/weave.batch.pmu
WHOLE=1  bin/counters batch lua33,musl1336,ctest220 4 31 "$out" pads/strict-0 pads/stweave-0 > data/stweave.strict.pmu
wc -l data/stweave.strict.pmu
sha256sum bin/mcweave
bin/counters cold lua33,musl1336,ctest220 0 0 "$out" bin/mcweave >data/mcweave.mhash 2>data/mcweave.pages
wc -l data/mcweave.pages
sha256sum bin/{counters,fold} data/symbolspace.sites
unset LIST EXTRA NO_FILES SINGLE
for variant in weave; do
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
        n=$(awk -v arm="$arm" '\''$1==arm {print $2}'\'' data/symbolspace.sites)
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
sha256sum -c data/chron.sha
unset LIST EXTRA NO_FILES SINGLE
for mode in batch strict; do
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
unset EXTRA
for path in /sys/devices/system/cpu/cpu2/cache/index*; do
    paste "$path"/{level,type,size,number_of_sets,ways_of_associativity,coherency_line_size}
done >data/cache.tsv
cat data/cache.tsv'
