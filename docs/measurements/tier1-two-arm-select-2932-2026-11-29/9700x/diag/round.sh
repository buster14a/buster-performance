head -1 /var/lib/buster-9700x/owner >> holds.txt
echo "== round 5: $(cat /proc/loadavg)" >> busy.txt
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6 >> busy.txt
for v in equal_after_00 equal_after_10 equal_after_20 equal_after_30 equal_before_00 equal_before_10 equal_before_20 equal_before_30; do
    taskset -c 2 ./diag $v > /dev/null
    taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o stat.csv ./diag $v > /dev/null
    s=$?
    printf '%s\t%s\t%s\t%s\t%s\n' 5 $v $(awk -F, '$3 ~ /^cycles/ { print $1 }' stat.csv) $(awk -F, '$3 ~ /^instructions/ { print $1 }' stat.csv) $s >> diag.tsv
done
