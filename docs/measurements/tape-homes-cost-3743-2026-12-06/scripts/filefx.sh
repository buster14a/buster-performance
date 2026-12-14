#!/bin/bash
# filefx.sh: is m22's kernel time final3's file's or its code's? The same bytes from the tree's file and from fresh
# copies, an empty unit 200 times each, three rounds, cycles in the kernel and page faults.
H=$HOME/buster-fast-bench/3743-claude-homes-cost

D=/tmp/3743-claude-homes-cost-rt/filefx; rm -rf $D; mkdir -p $D
EMPTY=$HOME/buster-fast-bench/3820-claude-g1/empty.c
for t in main2 final3 final5; do f=$H/shifts/$t/compiler-0; echo "$t $f $(sha256sum < $f | cut -c1-12) $(stat -c %y $f | cut -c1-19)"; cp $f $H/shifts/$t/copy-0; echo "$t $f $H/shifts/$t/copy-0" >> $D/files; done
inner()
{
    for r in 1 2 3; do
        while read -r t f g; do
            for which in $f $g; do
                perf stat -x, -e task-clock,cycles:k,page-faults -o $D/p -- taskset -c 2 bash -c "for i in \$(seq 200); do $which -c $EMPTY -o $D/e.o; done" 2> /dev/null
                printf '%s\t%s\t%s\t%s\t%s\n' $r $t $([ $which = $f ] && echo tree || echo copy) "$(awk -F, '$3=="task-clock"{printf "%.1f ms", $1}' $D/p)" "$(awk -F, '$3=="cycles:k"{printf "%.1f Mk", $1/1e6} $3=="page-faults"{printf " %d faults", $1}' $D/p | tr '\n' ' ')"
            done
        done < $D/files
    done
}
export -f inner; export D EMPTY
. $H/rt/common.sh; export D EMPTY; $LOCK bash -c inner
