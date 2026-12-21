#!/bin/bash
# One hold: where a one-lane link of an input's zl variant spends its cycles (perf record over 30 links after a warm-up),
# by symbol, user and kernel.   profile.sh INPUT
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
O=/dev/shm/inflate-census-claude
input=$1
cd $D || exit 1
mkdir -p $O
for v in none zl; do
    mapfile -t args < results/link-$input.args
    args=("${args[@]//VARIANT/$v}"); args=("${args[@]//LANES/1}"); args=("${args[@]//OUTPUT/$O/$input-$v-profile.out}")
    taskset -c 2 "${args[@]}" > /dev/null 2>&1 || exit 1
    printf '%s\n' '#!/bin/bash' 'for i in $(seq 30); do "$@" || exit 1; done' > $O/repeat.sh; chmod +x $O/repeat.sh
    taskset -c 2 perf record -q -F 20000 -e cycles -o $O/$input-$v.perf.data -- $O/repeat.sh "${args[@]}" > /dev/null 2>&1
    echo "record $v exit $?"
    perf report -i $O/$input-$v.perf.data --stdio --sort dso,symbol 2> /dev/null | grep -v '^$' | head -60 > results/profile-$input-$v.txt
    perf report -i $O/$input-$v.perf.data --stdio --sort dso 2> /dev/null | grep -v '^$' | head -20 > results/profile-$input-$v-dso.txt
done
rm -f $O/$input-*-profile.out $O/*.perf.data $O/repeat.sh
echo "profile done"
