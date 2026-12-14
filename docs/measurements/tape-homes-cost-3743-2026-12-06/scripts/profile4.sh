#!/bin/bash
# profile4.sh OUT TREE: COMPILES compiles of sqlite3.c by TREE placement 0 on CPU 2 under perf record of the front
# end's events (one lock hold): each event's samples by symbol into results/profile/OUT.EVENT.txt.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1 tree=$2
out=$W/results/profile
mkdir -p $out
cc=$SHIFTS/$tree/compiler-0
data=/dev/shm/3743-claude-homes-cost.$name.data
obj=/dev/shm/3743-claude-homes-cost.profile.o
loop="for i in \$(seq 1 ${COMPILES:-300}); do $cc $sqlite_flags -c $SQLITE/sqlite3.c -o $obj || exit 1; done"
events="-e cycles:u -c 100003 -e de_dispatch_stall_cycle_dynamic_tokens_part1.fp_sch_rsrc_stall:u -c 10007 -e de_dispatch_stall_cycle_dynamic_tokens_part1.load_queue_rsrc_stall:u -c 10007 -e de_dispatch_stall_cycle_dynamic_tokens_part1.store_queue_rsrc_stall:u -c 10007 -e de_dispatch_stall_cycle_dynamic_tokens_part2.retq:u -c 10007 -e de_dispatch_stall_cycle_dynamic_tokens_part1.int_phy_reg_file_rsrc_stall:u -c 10007 -e de_dispatch_stall_cycle_dynamic_tokens_part2.ex_flush_recovery:u -c 10007 -e ls_bad_status2.stli_other:u -c 101 -e ls_stlf:u -c 10007 -e l1-dcache-load-misses:u -c 1009"
$LOCK timeout -k 15 900 perf record -q $events -o $data -- taskset -c 2 bash -c "$loop" > $out/$name.wall 2> $out/$name.stderr
echo "exit $?" >> $out/$name.wall
rm -f $obj
perf report -i $data --stdio --comm compiler-0 --sort symbol -n --percent-limit 0.3 2> /dev/null | grep -v '^$' > $out/$name.front.txt
rm -f $data
grep -E "^# Samples|^# Event count|tape_cc_census|tape_cc_expr|front_lex_text|tape_cc_function" $out/$name.front.txt
