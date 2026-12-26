export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?set your unique owner}" EXCLUSIVE_TITLE="Wavefront 0C architecture bounds, profile" EXCLUSIVE_LINK="${EXCLUSIVE_LINK:?set your own claim URL}"; ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash -c 'set -eu; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2; test "$BUSTER_9700X_HELD" = 1; export BUSTER_CAMPAIGN_DIRECTORY=$PWD; out=$(mktemp -d /dev/shm/wf4961c.XXXXXXXX); trap '\''set +o pipefail; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg; date -u +%FT%TZ; find "$out" -depth -delete'\'' EXIT; set -o pipefail; sha256sum bin/{buster-wf-cc,counters,strict}
perf --version
for arm in buster-wf-cc strict; do
    if test "$arm" = strict; then projects="lua33 musl1336 ctest220"; else projects="sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk"; fi
    for p in $projects; do
        case "$p" in
            ctest220|shell) r=66;;
            lua33|sqlite3|lnk|radbin) r=30;;
            musl1336|raddbg) r=10;;
        esac
        for e in cycles branch-misses; do
            if test "$e" = cycles; then freq=113711; else freq=1879; fi
            f=data/p.$arm.$p.$e
            WHOLE=1 perf record -q --no-buildid --no-buildid-cache -c "$freq" -e "$e:u" -o "$out/stat" -- bin/counters batch "$p" "$r" 1 "$out" bin/$arm >/dev/null
            perf script -i "$out/stat" -F comm,ip,sym,dso | awk -v d="/bin/$arm)" '\''index($0,d){print $3}'\'' | LC_ALL=C sort | uniq -c | LC_ALL=C sort -rn > "$f"
            perf script -i "$out/stat" -D | awk '\''/PERF_RECORD_(LOST|THROTTLE|UNTHROTTLE)/{n++}END{print "throttle or lost records", n+0}'\'' 
            echo "$f"
            head -3 "$f"
            test -s "$f" || { perf script -i "$out/stat" -F comm,ip,sym,dso | sed -n '\''1,4p'\''; exit 2; }
            unlink "$out/stat"
        done
    done
done'
