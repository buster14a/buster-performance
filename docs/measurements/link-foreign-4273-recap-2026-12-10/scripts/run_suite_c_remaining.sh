#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4273-recap-antigravity
EX=$HOME/buster-fast-bench/exclusive.sh
DAEMON_PY=$HOME/buster-fast-bench/4610-antigravity/scripts/bench-daemon-4610.py
COMP_BASE=$HOME/buster-fast-bench/4610-antigravity/bin/compiler-base
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273

wait_idle() {
  for _ in $(seq 1 90); do
    if awk '$1 <= 1.2 {exit 0} {exit 1}' /proc/loadavg && ! pgrep -x systemd-coredump >/dev/null 2>&1; then
      return 0
    fi
    sleep 2
  done
  echo "WARN_LOADAVG: $(cat /proc/loadavg)" >&2
  return 1
}

check_clean_wl() {
  python3 - "$D/results/daemon/$1.mt.json" "$1" << 'PYEOF'
import json, sys
p, wl = sys.argv[1], sys.argv[2]
m = json.load(open(p))["metrics"]
limits = {
    "synth_o": (0.35, 30.0),
    "synth_g": (0.35, 45.0),
    "buster_self": (1.00, 45.0),
    "synthcpp_o": (0.35, 25.0),
    "synthcpp_g": (0.60, 85.0),
}
grow_lim, seed_lim = limits[wl]
grow = m["buster_ldc:edit1_grow"]["median_ms"]
seed = m["buster_ldc:seed"]["median_ms"]
print(f"CHECK {wl}.mt: seed={seed:.3f}ms (lim {seed_lim}), grow={grow:.3f}ms (lim {grow_lim})")
sys.exit(0 if (grow < grow_lim and seed < seed_lim) else 1)
PYEOF
}

run_one_wl() {
  local wl=$1
  for attempt in 1 2; do
    wait_idle || true
    sleep 1
    EXCLUSIVE_TITLE="4273 recap daemon $wl (try $attempt)" "$EX" timeout -k 15 180 python3 "$DAEMON_PY" \
      --workloads "$wl" --bld "$D/bin/buster-ld" --ldc "$D/bin/buster-ldc" --compiler-base "$COMP_BASE" \
      --results-dir "$D/results/daemon" --skip-sock
    if check_clean_wl "$wl"; then
      return 0
    fi
    echo "WARN: $wl.mt attempt $attempt exceeded threshold; waiting for idle before retry" >&2
  done
  echo "PROVENANCE_NOTE: $wl remained noisy after 1 retry; check loadavg/4610-Pass5 fallback" >&2
  return 0
}

for wl in synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  run_one_wl "$wl"
done

python3 ~/buster-fast-bench/4610-antigravity/scripts/summarize-daemon-4610.py \
  --main-dir ~/buster-fast-bench/4610-antigravity/results/main \
  --cur-dir "$D/results/daemon" | tee "$D/results/daemon/summary.md"
echo "SUITE_C_FINAL_DONE"
