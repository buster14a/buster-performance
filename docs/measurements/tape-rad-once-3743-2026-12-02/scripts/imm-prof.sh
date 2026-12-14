#!/usr/bin/env bash
# A unit of #include <immintrin.h> alone (and of <tmmintrin.h> and <immintrin.h>, as sha1.h has them), compiled with the
# RAD Debugger's options by r26pr: user cycles over five runs, then a profile; each step its own hold of the lock.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
compiler=$(realpath shifts-r26pr/compiler-0)
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p imm
printf '#include <tmmintrin.h>\n#include <immintrin.h>\n' > imm/imm_only.c
printf 'int imm_unit_marker;\n' > imm/empty.c
cd "$kit/raddebugger/build"
for f in imm_only empty; do
  BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-imm.bails "$compiler" "${rad_flags[@]}" ~/buster-fast-bench/3743-claude-rad/imm/$f.c -o /dev/shm/3743-imm.o; echo "$f status $? bails: $(cat /dev/shm/3743-imm.bails 2>/dev/null | head -c 100)"; rm -f /dev/shm/3743-imm.bails
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -r 5 -e cycles:u,instructions:u,cycles:k -x, -o ~/buster-fast-bench/3743-claude-rad/imm/$f.stat "$compiler" "${rad_flags[@]}" ~/buster-fast-bench/3743-claude-rad/imm/$f.c -o /dev/shm/3743-imm.o
  cat ~/buster-fast-bench/3743-claude-rad/imm/$f.stat | grep -v "^#" | grep -v "^$"
done
~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 10007 -o /dev/shm/3743-imm.data -- bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do "$@" -o /dev/shm/3743-imm.o; done' _ "$compiler" "${rad_flags[@]}" ~/buster-fast-bench/3743-claude-rad/imm/imm_only.c
perf report -i /dev/shm/3743-imm.data --no-children --sort symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > ~/buster-fast-bench/3743-claude-rad/imm/report.txt
rm -f /dev/shm/3743-imm.data /dev/shm/3743-imm.o
echo done
} > ~/buster-fast-bench/3743-claude-rad/imm.log 2>&1
