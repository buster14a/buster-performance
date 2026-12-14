#!/usr/bin/env bash
# Where the kernel's cycles go in raddbg_main.c's and metagen_main.c's compiles (once1): perf record of cycles:k.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
cat /proc/sys/kernel/perf_event_paranoid /proc/sys/kernel/kptr_restrict
compiler=$(realpath shifts-once1/compiler-0)
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p kprof
cd "$kit/raddebugger/build"
for unit in raddbg/raddbg_main metagen/metagen_main; do
  name=$(basename $unit)
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:k -c 20011 -o /dev/shm/3743-kprof.data -- bash -c 'for i in 1 2 3 4 5; do "$@" -o /dev/shm/3743-kprof.o; done' _ "$compiler" "${rad_flags[@]}" ../src/$unit.c
  perf report -i /dev/shm/3743-kprof.data --no-children --sort symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > ~/buster-fast-bench/3743-claude-rad/kprof/$name.txt
  rm -f /dev/shm/3743-kprof.data /dev/shm/3743-kprof.o
done
echo done
} > ~/buster-fast-bench/3743-claude-rad/kprof.log 2>&1
