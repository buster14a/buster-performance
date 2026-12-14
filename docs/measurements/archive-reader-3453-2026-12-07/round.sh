#!/bin/bash
# round.sh ROUND SUFFIX LISTS [NEW]: every list of LISTS read by each of the three compilers (main's as am, main's
# member-at-a-time reader alone as as, and compiler-NEW, an by default, as an), in an order that turns with the round;
# a line an archive, the compiler's label first.
cd ~/buster-fast-bench/3453-index-claude-fable/arch || exit 1
round=$1; suffix=$2; lists=$3; new=${4:-an}
orders=("am as an" "as an am" "an am as" "an as am" "as am an" "am an as")
order=${orders[$(( (round - 1) % 6 ))]}
for list in $lists/*.txt; do
    reads=$(basename $list | sed 's/-.*//')
    arguments=$(sed 's/^/--archive /' $list)
    for c in $order; do
        file=$c; [ $c = an ] && file=$new
        taskset -c 2 ../compiler-$file$suffix benchmark-import --reads $reads $arguments | sed "s/^/$c /"
    done
done
