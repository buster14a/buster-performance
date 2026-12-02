#!/usr/bin/env bash
# raddbg_main.c by r18b, plain or with extra flags: perf stat of 9 compiles (user and kernel cycles, instructions), then
# a user-cycles profile by symbol over 8 compiles. Usage: ndebug-one.sh OUT [FLAG...]
out=$1; shift
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source $kit/options.sh
cd $kit/raddebugger/build
c=~/buster-fast-bench/3743-claude-rad/shifts-r18b/compiler-0
taskset -c 2 $c "${rad_flags[@]}" "$@" ../src/raddbg/raddbg_main.c -o /dev/shm/3743-nd.o
taskset -c 2 perf stat -x, -r 9 -e cycles:u,cycles:k,instructions:u -o $out.stat $c "${rad_flags[@]}" "$@" ../src/raddbg/raddbg_main.c -o /dev/shm/3743-nd.o
taskset -c 2 perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-nd.data -- bash -c 'for i in 1 2 3 4 5 6 7 8; do "$@"; done' _ $c "${rad_flags[@]}" "$@" ../src/raddbg/raddbg_main.c -o /dev/shm/3743-nd.o
perf report -i /dev/shm/3743-nd.data --no-children --sort symbol -q --stdio -F sample,sym 2>/dev/null | sort -rn | head -120 > $out.report
rm -f /dev/shm/3743-nd.data /dev/shm/3743-nd.o
