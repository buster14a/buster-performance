#!/bin/bash
# phases5842.sh: one hold. Five alternating --time reports per build, lanes and input over a warm output
# (results/phases/INPUT.MODE.BUILD.txt), then a user-mode perf profile of one-lane links (results/phases/INPUT.BUILD.perf.txt).
D=$HOME/buster-fast-bench/5842-claude
cd $D || exit 2
mkdir -p results/phases
for input in synthcpp_o synth_o hello_static; do
    mkdir -p /dev/shm/5842-claude/$input
    for m in 1t mt; do for r in 0 1 2 3 4 5; do for b in p4871 main; do for e in "" _eq; do
        IFS=$'\t' read -r -a f < <(grep -P "^$b${e}_$m\t" lists/$input.h1.list)
        pin=(); [ $m = 1t ] && pin=(taskset -c 2)
        "${pin[@]}" "${f[@]:3}" --time 2>&1 | { [ $r = 0 ] && cat > /dev/null || cat >> results/phases/$input.$m.$b$e.txt; }
    done; done; done; done
    n=20; [ $input = hello_static ] && n=300
    for b in p4871 main; do
        IFS=$'\t' read -r -a f < <(grep -P "^${b}_1t\t" lists/$input.h1.list)
        printf '#!/bin/bash\nfor i in $(seq %d); do %s > /dev/null 2>&1; done\n' $n "$(printf '%q ' "${f[@]:3}")" > /dev/shm/5842-claude/loop.sh
        taskset -c 2 perf record -q -F 5000 -e cycles:u -o /dev/shm/5842-claude/p.data bash /dev/shm/5842-claude/loop.sh 2> /dev/null
        perf report -i /dev/shm/5842-claude/p.data --comm $b-a --no-children --stdio -g none -n --percent-limit 1 2>/dev/null > results/phases/$input.$b.perf.txt
    done
    rm -rf /dev/shm/5842-claude/$input
done
rm -f /dev/shm/5842-claude/p.data /dev/shm/5842-claude/loop.sh
