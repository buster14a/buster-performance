export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, traffic" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/{paths,stpaths}
for mode in batch cold strict; do
    projects=lua33,musl1336,ctest220
    a=paths
    m=batch
    if test "$mode" = batch; then projects=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk; fi
    if test "$mode" = strict; then a=stpaths; fi
    if test "$mode" = cold; then m=cold; fi
    bin/counters "$m" "$projects" 0 0 "$out" bin/$a >data/$mode.pathhash 2>data/$mode.paths
    wc -l data/$mode.paths
done
sha256sum bin/{counters,fold,dybase,dystrict}
export LIST=0
for mode in batch cold strict; do
    driver=dybase
    actual=batch
    n=59352
    projects="lua33 musl1336 ctest220"
    case $mode in
        batch) projects="sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk";;
        cold) actual=cold;;
        strict) driver=dystrict; n=59152;;
    esac
    for p in $projects; do
        processes=1
        if test $mode = cold; then
            case $p in lua33) processes=33;; musl1336) processes=1336;; ctest220) processes=220;; esac
        fi
        if test $p = lnk; then export EXTRA='\''-D__TIME__="12:34:56"'\''; else unset EXTRA; fi
        bin/counters "$actual" "$p" 0 0 "$out" bin/buster-wf-cc > "$out/hash"
        bin/counters "$actual" "$p" 0 0 "$out" bin/$driver >>"$out/hash" 2>"$out/traffic"
        grep '\''^files'\'' "$out/hash" >> data/meters.hash
        awk '\''$1=="files"{if (a && a!=$8) exit 2; a=$8;n++}END{if(n!=2) exit 3}'\'' "$out/hash"
        bin/fold "$out/traffic" "$n" "$processes" > data/tr.$mode.$p
        wc -l data/tr.$mode.$p
    done
done
unset LIST EXTRA

export WHOLE=1 NO_FILES=1 SINGLE=1
sha256sum bin/{nothing,nano,sources,skim,seek,replace}
bin/counters batch sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk 27 7 "$out" bin/buster-wf-cc bin/nano bin/sources bin/skim bin/seek bin/replace > data/min.batch
bin/counters cold lua33,musl1336,ctest220 21 7 "$out" bin/buster-wf-cc bin/nano bin/sources bin/skim bin/seek bin/replace > data/min.cold
wc -l data/min.*'
