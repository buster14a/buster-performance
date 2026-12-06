#!/bin/bash
# One hold: where buster's CPU goes on the C++ -g link. perf record of the process (user and kernel) on 8 lanes and on
# 1 lane with no output file there, and on 1 lane writing over the previous link's output; then perf report by symbol.
# Then buster_1t timed six rounds in three states of the output path: absent, a 461 MB file (the size the other
# linkers write), and buster's own 777 MB output.
D=$HOME/buster-fast-bench/linkers-claude
cd $D
mkdir -p results/profile /dev/shm/linkers-claude/synthcpp_g
out=/dev/shm/linkers-claude/synthcpp_g/one.out
cat /proc/sys/kernel/perf_event_paranoid /proc/sys/kernel/kptr_restrict > results/profile/settings.txt
grep -E 'MemFree|Shmem:|AnonHugePages' /proc/meminfo >> results/profile/settings.txt
for name in buster buster_1t buster_1t_over; do
    list=synthcpp_g.one1t
    config=$name
    [ $name = buster ] && list=synthcpp_g.onemt
    [ $name = buster_1t_over ] && config=buster_1t
    line=$(awk -F'\t' -v n=$config '$1 == n' scripts/lists/$list.list)
    IFS=$'\t' read -r -a f <<< "$line"
    args=("${f[@]:3}")
    rm -f /dev/shm/linkers-claude/synthcpp_g/*
    "${args[@]}" > /dev/null 2>&1
    [ $name != buster_1t_over ] && rm -f /dev/shm/linkers-claude/synthcpp_g/*
    if [ "${f[1]}" = all ]; then
        perf record -F 4999 -g -o results/profile/$name.data -- "${args[@]}" > results/profile/$name.record.txt 2>&1
    else
        taskset -c "${f[1]}" perf record -F 4999 -g -o results/profile/$name.data -- "${args[@]}" > results/profile/$name.record.txt 2>&1
    fi
    echo "exit $?" >> results/profile/$name.record.txt
    rm -f /dev/shm/linkers-claude/synthcpp_g/*
    perf report -i results/profile/$name.data --no-children --sort sym --stdio --percent-limit 0.5 -g none > results/profile/$name.symbols.txt 2>&1
    perf report -i results/profile/$name.data --no-children --sort dso --stdio -g none > results/profile/$name.dso.txt 2>&1
    perf report -i results/profile/$name.data --children --sort sym --stdio --percent-limit 3 -g caller,0.5,callee --max-stack 12 > results/profile/$name.callers.txt 2>&1
    rm -f results/profile/$name.data
done
line=$(awk -F'\t' '$1 == "buster_1t"' scripts/lists/synthcpp_g.one1t.list)
IFS=$'\t' read -r -a f <<< "$line"
args=("${f[@]:3}")
TIMEFORMAT='%3R %3U %3S'
printf 'round\tstate\twall_s\tuser_s\tsys_s\n' > results/profile/output-state.tsv
for round in 0 1 2 3 4 5 6; do
    for state in absent over461 over777; do
        rm -f /dev/shm/linkers-claude/synthcpp_g/*
        [ $state = over461 ] && head -c 461402800 /dev/zero > $out && chmod 755 $out
        [ $state = over777 ] && taskset -c 2 "${args[@]}" > /dev/null 2>&1
        sleep 0.2
        t=$( { time taskset -c 2 "${args[@]}" > /dev/null 2>&1; } 2>&1 )
        printf '%s\t%s\t%s\n' $round $state "$(echo $t | tr ' ' '\t')" >> results/profile/output-state.tsv
    done
done
rm -rf /dev/shm/linkers-claude/synthcpp_g
grep -E 'MemFree|Shmem:|AnonHugePages' /proc/meminfo >> results/profile/settings.txt
