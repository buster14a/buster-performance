#!/bin/bash
# One hold: where a variant's decoder spends its cycles on self/zl, and its store-to-load conflicts.
#   profile.sh VARIANT   (bin/census-VARIANT from ab.sh; results/profile-VARIANT.txt)
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
S=$D/steps
cd $D || exit 1
v=$1
perf list 2>/dev/null | grep -i -E "stl|ls_bad|ls_dispatch|store_to_load" | head -20
perf record -q -e cycles:u -c 200003 -o /dev/shm/inflate-steps-claude.data taskset -c 2 $S/bin/census-$v --rounds 31 --group self/zl inputs/self/zl/*.o > /dev/null 2> $S/results/profile-$v.err
echo "record exit $?"
perf report -i /dev/shm/inflate-steps-claude.data --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -12 > $S/results/profile-$v.txt
perf annotate -i /dev/shm/inflate-steps-claude.data --stdio -M intel --no-source inflate_zlib 2>/dev/null | grep -v "^\s*0.00 *:" | awk '$1+0 >= 0.25 || /^ *Percent/' >> $S/results/profile-$v.txt
perf annotate -i /dev/shm/inflate-steps-claude.data --stdio -M intel --no-source inflate_zlib 2>/dev/null > $S/results/annotate-$v.txt
rm -f /dev/shm/inflate-steps-claude.data
perf stat -x, -e cycles:u,instructions:u,ls_bad_status2.stli_other:u,ls_stlf:u,ls_dispatch.ld_st_dispatch:u,ex_ret_brn_misp:u taskset -c 2 $S/bin/census-$v --rounds 31 --group self/zl inputs/self/zl/*.o 2>&1 > /dev/null | grep -v "^census" >> $S/results/profile-$v.txt
echo "stat exit $?"
