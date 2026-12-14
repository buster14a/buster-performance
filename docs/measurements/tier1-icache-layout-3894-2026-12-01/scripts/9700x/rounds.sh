#!/usr/bin/env bash
# rounds.sh OUT ROUNDS NAMES...: ROUNDS rounds, each one hold of the lock: every padding (exe/st-NAME-s*) and NAME, the
# names rotated by round and padding and reversed every other cycle, each run pinned to CPU 2 under perf stat (EVENTS).
# A line per run to OUT/runs.txt: "st PAD ROUND NAME status=RC event=count ...". ASLR as the system has it.
set -u
. $(dirname $0)/common.sh
out=$W/$1 rounds=$2; shift 2
names="$*"
mkdir -p $out
EVENTS=${EVENTS:-cycles:u,instructions:u,ic_tag_hit_miss.instruction_cache_miss:u,ic_cache_fill_l2:u,L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u}
first=$(echo $names | awk '{print $1}')
shifts=$(ls $W/exe | sed -n "s/^st-$first-s//p" | sort -n | tr "\n" " ")
cat > $out/round.sh <<ROUND
#!/usr/bin/env bash
r=\$1
. $W/common.sh
rotation() {
    local n=\$(echo $names | wc -w) list
    list=\$(echo $names | tr ' ' '\n' | awk -v k=\$(( \$1 % n )) -v n=\$n '{ a[NR - 1] = \$0 } END { for (i = 0; i < n; i++) print a[(i + k) % n] }')
    if [ \$(( (\$1 / n) % 2 )) = 1 ]; then list=\$(echo "\$list" | tac); fi
    echo \$list
}
{ echo "\$(date -u +%FT%TZ) round \$r start: \$(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -4; } >> $out/busy.txt
k=0
T=\$(mktemp -d /tmp/claude3894.XXXXXX)
for n in $shifts; do
    for t in \$(rotation \$(( r + k ))); do
        d=\$(mktemp -d /dev/shm/st3894.XXXXXX) && mkdir \$d/db \$d/tmp
        rm -f \$T/one.txt
        (cd \$d/db && SQLITE_TMPDIR=\$d/tmp taskset -c 2 perf stat -x, -e $EVENTS -o \$T/one.txt $W/exe/st-\$t-s\$n $STOPTS speedtest1.db > /dev/null 2>&1)
        rc=\$?
        rm -rf \$d
        awk -F, -v head="st \$n \$r \$t" -v rc=\$rc 'BEGIN { ORS = ""; print head " status=" rc } /^[0-9]/ { e = \$3; sub(/:u\$/, "", e); print " " e "=" \$1 } END { print "\n" }' \$T/one.txt >> $out/runs.txt
    done
    k=\$((k + 1))
done
rm -rf \$T
echo "\$(date -u +%FT%TZ) round \$r end: \$(cat /proc/loadavg)" >> $out/busy.txt
ROUND
chmod +x $out/round.sh
echo "$(date -u +%FT%TZ) start: $rounds rounds of $names over $(echo $shifts | wc -w) paddings" >> $out/log.txt
for r in $(seq 1 $rounds); do
    $L timeout -k 5 900 $out/round.sh $r 2>> $out/lock.txt
    echo "$(date -u +%FT%TZ) round $r exit $?" >> $out/log.txt
done
echo "$(date -u +%FT%TZ) done: $(grep -vc ' status=0 ' $out/runs.txt) failed runs of $(wc -l < $out/runs.txt)" >> $out/log.txt
touch $out/done
