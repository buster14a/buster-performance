#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5249-warm-stack"
BIN="$BASE/bin"
OUT="$BASE/out/part_a3"
mkdir -p "$OUT"
LOG="$OUT/part_a3.log"
: > "$LOG"

run_ipc() {
  local tag="$1" cpus="$2" workers="$3" sock="$4" spin_us="$5" mode="$6" threads="$7" reqs="$8" reps="$9" extra="${10:-}"
  "$BASE/run_locked.sh" "a3_${tag}" 120 bash -c "
    set -euo pipefail
    READY='/dev/shm/census_a3_ready_$$.txt'
    rm -f \"\$READY\"
    '$BIN/wf_stub_server' --sock '$sock' --workers '$workers' --cpus '$cpus' --spin-us '$spin_us' --ready \"\$READY\" &
    SPID=\$!
    trap 'kill -TERM \$SPID 2>/dev/null || true; wait \$SPID 2>/dev/null || true; rm -f \"\$READY\"' EXIT
    for i in \$(seq 1 200); do [ -f \"\$READY\" ] && break; sleep 0.01; done
    '$BIN/wf_ipc_bench' --sock '$sock' --mode '$mode' --cpus '$cpus' --threads '$threads' --reqs '$reqs' --reps '$reps' --warmup 1 --label '${tag}' $extra
    python3 '$BASE/perf_wrap.py' '$cpus' '${tag}_perf' '$OUT/perf_${tag}.json' \
      '$BIN/wf_ipc_bench' --sock '$sock' --mode '$mode' --cpus '$cpus' --threads '$threads' --reqs '$reqs' --reps 1 --warmup 0 --label '${tag}_p' $extra
    kill -TERM \$SPID
    wait \$SPID || true
    trap - EXIT
    rm -f \"\$READY\"
  " | tee -a "$LOG"
}

# === 1-core (CPU 2) ===
# In-parent IPC floor (no spawn: #5280 best-case ceiling)
run_ipc "a3_1c_inproc_ka_path"      "2" 1 "/dev/shm/wf_stub_1c.sock" 0 "inproc-keepalive" 1 1336 9 ""
run_ipc "a3_1c_inproc_ka_abs"       "2" 1 "@wf_stub_1c_abs"          0 "inproc-keepalive" 1 1336 9 ""
run_ipc "a3_1c_inproc_reconn_abs"   "2" 1 "@wf_stub_1c_abs"          0 "inproc-reconnect" 1 1336 9 ""
run_ipc "a3_1c_inproc_memfd_fresh"  "2" 1 "@wf_stub_1c_abs"          0 "inproc-keepalive" 1 1336 9 "--memfd"
run_ipc "a3_1c_inproc_memfd_reuse"  "2" 1 "@wf_stub_1c_abs"          0 "inproc-keepalive" 1 1336 9 "--reuse-memfd"

# Spawned freestanding nostdlib client (#5249 Step 1: 500 reqs + 1,336 reqs)
run_ipc "a3_1c_spawn_nostd_path_500"   "2" 1 "/dev/shm/wf_stub_1c.sock" 0  "spawn" 1 500  7 "--client $BIN/wf_client_nostdlib"
run_ipc "a3_1c_spawn_nostd_abs_500"    "2" 1 "@wf_stub_1c_abs"          0  "spawn" 1 500  7 "--client $BIN/wf_client_nostdlib"
run_ipc "a3_1c_spawn_nostd_abs_1336"   "2" 1 "@wf_stub_1c_abs"          0  "spawn" 1 1336 5 "--client $BIN/wf_client_nostdlib"
run_ipc "a3_1c_spawn_nostd_memfd_1336" "2" 1 "@wf_stub_1c_abs"          0  "spawn" 1 1336 5 "--client $BIN/wf_client_nostdlib --memfd"
run_ipc "a3_1c_spawn_nostd_spin50_500" "2" 1 "@wf_stub_1c_abs"          50 "spawn" 1 500  7 "--client $BIN/wf_client_nostdlib"
run_ipc "a3_1c_spawn_glibc_abs_500"    "2" 1 "@wf_stub_1c_abs"          0  "spawn" 1 500  5 "--client $BIN/wf_client_glibc"

# === 8-core (CPUs 0-7) ===
run_ipc "a3_8c_inproc_ka_abs"          "0-7" 8 "@wf_stub_8c_abs" 0  "inproc-keepalive" 8 1336 9 ""
run_ipc "a3_8c_inproc_memfd_fresh"     "0-7" 8 "@wf_stub_8c_abs" 0  "inproc-keepalive" 8 1336 9 "--memfd"
run_ipc "a3_8c_spawn_nostd_path_1336"  "0-7" 8 "/dev/shm/wf_stub_8c.sock" 0 "spawn" 8 1336 7 "--client $BIN/wf_client_nostdlib"
run_ipc "a3_8c_spawn_nostd_abs_1336"   "0-7" 8 "@wf_stub_8c_abs" 0  "spawn" 8 1336 7 "--client $BIN/wf_client_nostdlib"
run_ipc "a3_8c_spawn_nostd_memfd_1336" "0-7" 8 "@wf_stub_8c_abs" 0  "spawn" 8 1336 7 "--client $BIN/wf_client_nostdlib --memfd"
run_ipc "a3_8c_spawn_nostd_spin50_1336" "0-7" 8 "@wf_stub_8c_abs" 50 "spawn" 8 1336 7 "--client $BIN/wf_client_nostdlib"
