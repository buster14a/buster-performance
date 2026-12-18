#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5291-wf-watch"
SHM="/dev/shm/census_5291"
PA="$BASE/bin/part_a_watch"
PW="$BASE/bin/perf_wrap"
PF="$BASE/out/perf"
EV="cycles:u,cycles:k,instructions:u,minor-faults"
mkdir -p "$BASE/btrfs_work/lat_dir" "$SHM/lat_dir" \
         "$BASE/btrfs_work/burst_dir" "$SHM/burst_dir" \
         "$BASE/btrfs_work/ovf_dir" "$SHM/ovf_dir" "$PF"

"$BASE/scripts/run_locked.sh" part_a3_save_lat_fix 120 bash -c "
  set -euo pipefail
  echo \"=== A.3a SINGLE-FILE SAVE-TO-EVENT LATENCY (tmpfs & btrfs) ===\"
  for pair in \"tmpfs:$SHM/lat_dir\" \"btrfs:$BASE/btrfs_work/lat_dir\"; do
    fs=\${pair%%:*}
    dir=\${pair#*:}
    \"$PA\" save-latency \"\${fs}_direct_4k\"          \"\$dir\" direct_otrunc           4096    150 3 2
    \"$PA\" save-latency \"\${fs}_direct_64k\"         \"\$dir\" direct_otrunc           65536   150 3 2
    \"$PA\" save-latency \"\${fs}_direct_1m\"          \"\$dir\" direct_otrunc           1048576 100 3 2
    \"$PA\" save-latency \"\${fs}_vscode_4k\"          \"\$dir\" atomic_vscode           4096    150 3 2
    \"$PA\" save-latency \"\${fs}_vscode_64k\"         \"\$dir\" atomic_vscode           65536   150 3 2
    \"$PA\" save-latency \"\${fs}_vscode_full_4k\"     \"\$dir\" atomic_vscode_fullmask  4096    150 3 2
    \"$PA\" save-latency \"\${fs}_vscode_closeonly\"   \"\$dir\" atomic_vscode_closeonly 4096   50  3 2
    \"$PA\" save-latency \"\${fs}_vim_4k\"             \"\$dir\" atomic_vim              4096    150 3 2
    \"$PA\" save-latency \"\${fs}_vim_full_4k\"        \"\$dir\" atomic_vim_fullmask     4096    150 3 2
    \"$PA\" save-latency \"\${fs}_direct_4k_samecpu\"  \"\$dir\" direct_otrunc           4096    150 2 2
    \"$PA\" save-latency \"\${fs}_vscode_4k_samecpu\"  \"\$dir\" atomic_vscode           4096    150 2 2
  done
" | tee "$BASE/out/part_a3_save_lat_full.log"

"$BASE/scripts/run_locked.sh" part_a3_burst 120 bash -c "
  set -euo pipefail
  echo \"=== A.3b BURST SAVES (10, 50, 200 FILES; DIRECT & ATOMIC; tmpfs & btrfs) ===\"
  for pair in \"tmpfs:$SHM/burst_dir\" \"btrfs:$BASE/btrfs_work/burst_dir\"; do
    fs=\${pair%%:*}
    dir=\${pair#*:}
    for mode in burst_direct burst_atomic; do
      for n in 10 50 200; do
        sub=\"\${dir}/\${mode}_\${n}\"
        rm -rf \"\$sub\" && mkdir -p \"\$sub\"
        \"$PW\" 2,3 \"a3_\${fs}_\${mode}_\${n}\" \"$PF/a3_\${fs}_\${mode}_\${n}.json\" \"$EV\" \
          \"$PA\" burst-save \"\${fs}_\${mode}_\${n}\" \"\$sub\" \"\$mode\" \"\$n\" 4096 25 3 2
      done
    done
  done
  echo \"=== A.3c IN_Q_OVERFLOW EMPIRICAL PROBE (20,000 events > max_queued_events=16384) ===\"
  \"$PW\" 2 a3_ovf_tmpfs \"$PF/a3_ovf_tmpfs.json\" \"$EV\" taskset -c 2 \"$PA\" overflow-probe \"$SHM/ovf_dir\" 20000
  \"$PW\" 2 a3_ovf_btrfs \"$PF/a3_ovf_btrfs.json\" \"$EV\" taskset -c 2 \"$PA\" overflow-probe \"$BASE/btrfs_work/ovf_dir\" 20000
" | tee "$BASE/out/part_a3_burst.log"
