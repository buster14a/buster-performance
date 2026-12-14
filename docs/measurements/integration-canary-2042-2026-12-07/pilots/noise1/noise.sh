#!/usr/bin/env bash
# buster#2042 pilot, outside the frozen experiment: A/A noise of the Lua unit and SQLite sentinels under three page
# conditions, in one hold. Products go to /dev/shm; nothing is written to btrfs during a capture.
set -uo pipefail
root=$HOME/buster-fast-bench/2042-claude
out=$1
mkdir -p "$out"
source <(grep -v -E '^(experiment_sha256|frozen_host|collector_source)=' "$root/frozen/suite.sh")
collector="$root/trees/base/build/placements/compiler-0"
cp /var/lib/buster-9700x/owner "$out/lock-owner.txt"
vm() { grep -E '^(compact_stall|thp_fault_alloc|thp_fault_fallback|pgmigrate_success|thp_collapse_alloc) ' /proc/vmstat | tr '\n' ' '; echo; }
for condition in default pages0 pages0-nohelper; do
  for sentinel in lua-unit-object sqlite-object; do
    case $condition in
      default) envs=() ;;
      pages0) envs=(BUSTER_HUGE_PAGES=0) ;;
      pages0-nohelper) envs=(BUSTER_HUGE_PAGES=0 BUSTER_EXIT_HELPER=0) ;;
    esac
    shm=$(mktemp -d /dev/shm/canary-2042-noise.XXXXXXXX)
    sentinel_arguments "$sentinel" "$shm"
    builds=()
    for role in main head main-again; do for p in "${placements[@]}"; do builds+=(--build "$role" "$(executable "$sentinel" base "$p")"); done; done
    rounds=15; [[ $sentinel == sqlite-object ]] && rounds=9
    sync
    { echo "before $(vm)"; } > "$out/$condition-$sentinel.vm"
    (cd "$(sentinel_directory "$sentinel")" && env "${envs[@]}" timeout -k 5s 60s taskset -c 2 "$collector" time-runs --runs $rounds --warmups 1 --copies 1 --directory "$shm" "${builds[@]}" --list "${arguments[@]}") > "$shm/observations.txt" 2>&1
    { echo "after $(vm)"; } >> "$out/$condition-$sentinel.vm"
    cp "$shm/observations.txt" "$out/$condition-$sentinel.txt"
    rm -rf -- "$shm"
  done
done
cat /proc/loadavg > "$out/load-after"
