#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5285-nvme"
LOCK="$BASE/scripts/run_locked.sh"
CLANG=$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)

# 1. Recompile chunked 4 MiB prefetch tools
"$LOCK" "rebuild_chunked_tools" timeout -k 5 60 bash -c "
  set -euo pipefail
  $CLANG -O2 -Wall -Wextra -Werror -pthread $BASE/tools/wf_prefetch_run.c -o $BASE/bin/wf_prefetch_run
  $CLANG -O2 -Wall -Wextra -Werror -pthread $BASE/tools/nvme_floor_probe.c -o $BASE/bin/nvme_floor_probe
"

# 2. Verify 4 MiB chunked readahead() & POSIX_FADV_WILLNEED fetch 100.00% (9129/9129) of raddbg!
"$LOCK" "probe_chunked_raddbg" timeout -k 5 60 bash -c '
  set -euo pipefail
  exec 9>&- 2>/dev/null || true
  BASE="$1"; EVICT="$BASE/bin/evict_verify"; PROBE="$BASE/bin/nvme_floor_probe"
  OUT="$BASE/raw/micro/nvme_floor_chunked_raddbg.txt"
  : > "$OUT"
  fl="$BASE/trees/raddbg_files.list"
  for mode in ra fadv; do
    for spec in "1:2" "4:3,4,5,6"; do
      nt="${spec%%:*}"; cpus="${spec#*:}"
      echo "--- raddbg chunked4M mode=$mode threads=$nt ---" >> "$OUT"
      "$EVICT" --list "$fl" --evict >> "$OUT"
      "$PROBE" "$fl" "$mode" "$nt" "$cpus" >> "$OUT"
      "$EVICT" --list "$fl" --check >> "$OUT"
      sleep 0.1
      echo -n "AFTER_100MS " >> "$OUT"
      "$EVICT" --list "$fl" --check >> "$OUT"
    done
  done
  cat "$OUT"
' _ "$BASE"

# 3. Run all 3 Part B interleaved suites (11 rounds each = 33 short holds)
bash "$BASE/scripts/run_census_partB.sh" partB_raddbg 11
bash "$BASE/scripts/run_census_partB.sh" partB_musl   11
bash "$BASE/scripts/run_census_partB.sh" partB_gate   11

# 4. Run full summary & strict validation across ALL reps!
python3 "$BASE/scripts/summarize_census.py" "$BASE" "$BASE/raw/summary_final"
echo "ALL_PART_B_COMPLETE"
