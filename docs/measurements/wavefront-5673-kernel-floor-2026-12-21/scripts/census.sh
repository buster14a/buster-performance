#!/usr/bin/env bash
# One census step of one corpus, run under the lock by queue.sh (buster#5673).
# usage: census.sh CORPUS STEP [RUNS]
set -uo pipefail
W=$HOME/buster-fast-bench/5673-claude
C=$1; STEP=$2; R=${3:-1}
OUT=/dev/shm/5673/$C; mkdir -p "$OUT"; . "$W/corp.sh"; args_for "$C"
RES=$W/res/$C; mkdir -p "$RES"
CC=$W/bin/buster-wf-cc
cd "$RUNDIR"
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults,major-faults,context-switches,cpu-migrations
vm() { grep -E '^(thp_fault_alloc|thp_fault_fallback|thp_zero_page_alloc|pgfault|pgalloc_normal|pgalloc_dma32|pgfree|thp_split_page|thp_collapse_alloc) ' /proc/vmstat; }
clean() { case "$C" in lua|musl) rm -f "$RUNDIR"/*.o ;; *) rm -f "$OUT/o.o" ;; esac; }
case "$STEP" in
smoke)
  clean; "$CC" "${ARGS[@]}"; rc=$?
  case "$C" in lua|musl) n=$(ls "$RUNDIR"/*.o | wc -l) ;; *) n=$(stat -c %s "$OUT/o.o") ;; esac
  echo "$C rc=$rc objects_or_bytes=$n" | tee "$RES/smoke.txt"
  case "$C" in lua|musl) cat "$RUNDIR"/*.o | sha256sum ;; *) sha256sum < "$OUT/o.o" ;; esac >> "$RES/smoke.txt"
  ;;
stat_ow)   # objects overwritten in place
  "$CC" "${ARGS[@]}" || exit 1
  vm > "$RES/vm_before.txt"
  taskset -c 2 perf stat -x, -r "$R" -e "$EV" -o "$RES/stat_ow.csv" -- "$CC" "${ARGS[@]}" || exit 1
  vm > "$RES/vm_after.txt"
  ;;
stat_fresh)   # objects created anew each run
  case "$C" in lua|musl) PRE="rm -f $RUNDIR/*.o" ;; *) PRE="rm -f $OUT/o.o" ;; esac
  taskset -c 2 perf stat -x, -r "$R" --pre "$PRE" -e "$EV" -o "$RES/stat_fresh.csv" -- "$CC" "${ARGS[@]}" || exit 1
  ;;
strace)
  "$CC" "${ARGS[@]}" || exit 1
  strace -f -k -o "$RES/strace_k_ow.txt" "$CC" "${ARGS[@]}" || exit 1
  clean
  strace -f -o "$RES/strace_fresh.txt" "$CC" "${ARGS[@]}" || exit 1
  strace -f -c -o "$RES/strace_c_ow.txt" "$CC" "${ARGS[@]}" || exit 1
  ;;
pf)
  "$CC" "${ARGS[@]}" || exit 1
  taskset -c 2 perf record -q -e page-faults -c 1 -d -g -o /dev/shm/5673/pf.data -- "$CC" "${ARGS[@]}" || exit 1
  perf script -i /dev/shm/5673/pf.data -F addr,ip,sym 2>/dev/null > "$RES/pf_ow.txt"
  clean
  taskset -c 2 perf record -q -e page-faults -c 1 -d -g -o /dev/shm/5673/pf.data -- "$CC" "${ARGS[@]}" || exit 1
  perf script -i /dev/shm/5673/pf.data -F addr,ip,sym 2>/dev/null > "$RES/pf_fresh.txt"
  rm -f /dev/shm/5673/pf.data
  ;;
smaps)   # the address space as the compile leaves it: exit_group is held 2 s while smaps is read
  "$CC" "${ARGS[@]}" || exit 1
  strace -f -o "$RES/smaps_strace.txt" -e trace=mmap,munmap,madvise,process_madvise,exit_group -e inject=exit_group:delay_enter=2000000 "$CC" "${ARGS[@]}" &
  sleep 1
  pid=$(pgrep -x buster-wf-cc | head -1)
  cat "/proc/$pid/smaps" > "$RES/smaps.txt"; grep -E '^(VmPeak|VmSize|VmRSS|VmHWM|RssAnon|RssFile|RssShmem|VmPTE)' "/proc/$pid/status" > "$RES/status.txt"
  wait
  ;;
prof)    # R runs sampled every 100,003 cycles, kernel chains, bucketed by entry reason
  "$CC" "${ARGS[@]}" || exit 1
  export CC R
  perf record -q -e cycles -c 100003 --kernel-callchains -g -o /dev/shm/5673/prof.data -- taskset -c 2 bash -c 'for ((i=0;i<R;i++)); do "$CC" "$@" || exit 1; done' _ "${ARGS[@]}" || exit 1
  perf report -i /dev/shm/5673/prof.data --stats 2>/dev/null | grep -E 'SAMPLE events|THROTTLE|LOST' > "$RES/prof_stats.txt"
  perf script -i /dev/shm/5673/prof.data -F comm,ip,sym 2>/dev/null | "$W/bin/kbucket" buster-wf-cc > "$RES/prof_buckets.tsv"
  echo "runs $R" >> "$RES/prof_stats.txt"
  rm -f /dev/shm/5673/prof.data
  ;;
prof_fresh)
  export CC R C RUNDIR OUT
  perf record -q -e cycles -c 100003 --kernel-callchains -g -o /dev/shm/5673/prof.data -- taskset -c 2 bash -c 'for ((i=0;i<R;i++)); do case "$C" in lua|musl) rm -f "$RUNDIR"/*.o ;; *) rm -f "$OUT/o.o" ;; esac; "$CC" "$@" || exit 1; done' _ "${ARGS[@]}" || exit 1
  perf report -i /dev/shm/5673/prof.data --stats 2>/dev/null | grep -E 'SAMPLE events|THROTTLE|LOST' > "$RES/prof_fresh_stats.txt"
  perf script -i /dev/shm/5673/prof.data -F comm,ip,sym 2>/dev/null | "$W/bin/kbucket" buster-wf-cc > "$RES/prof_fresh_buckets.tsv"
  echo "runs $R" >> "$RES/prof_fresh_stats.txt"
  rm -f /dev/shm/5673/prof.data
  ;;
*) echo "unknown step $STEP" >&2; exit 2 ;;
esac
