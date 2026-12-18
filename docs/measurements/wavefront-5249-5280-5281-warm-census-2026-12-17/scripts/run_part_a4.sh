#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5249-warm-stack"
BIN="$BASE/bin"
MAN="$BASE/manifests"
OUT="$BASE/out/part_a4"
REF="$BASE/out/part_a1_a2/ref_cold_sha256.txt"
SHM="/dev/shm/census_5249"
mkdir -p "$OUT"
LOG="$OUT/part_a4.log"
: > "$LOG"

# Part A.4a: Persistent warm wf_server_proto receiving TU requests one-by-one over Unix socket (in-process keepalive client)
run_warm_inproc() {
  local tag="$1" corpus="$2" cpus="$3" workers="$4" reps="$5" perf_reps="$6" drv_extra="$7" srv_extra="${8:-}"
  "$BASE/run_locked.sh" "a4a_${tag}" 180 bash -c "
    set -euo pipefail
    SOCK='@wf_srv_${tag}_$$'
    READY='/dev/shm/wf_srv_ready_$$.txt'
    STATS='$OUT/stats_${tag}.tsv'
    rm -f \"\$READY\" \"\$STATS\"
    rm -rf '$SHM/${corpus}_warm' && mkdir -p '$SHM/${corpus}_warm'
    '$BIN/wf_server_proto' --sock \"\$SOCK\" --workers '$workers' --cpus '$cpus' --ready \"\$READY\" --stats \"\$STATS\" $srv_extra &
    SPID=\$!
    trap 'kill -TERM \$SPID 2>/dev/null || true; wait \$SPID 2>/dev/null || true; rm -f \"\$READY\"' EXIT
    for i in \$(seq 1 300); do [ -f \"\$READY\" ] && break; sleep 0.01; done
    # Run warmup (2 passes: pass 0 = first-ever into empty warm engine, pass 1 = fully cached) + reps timed
    '$BIN/wf_warm_driver' --sock \"\$SOCK\" --cmd-file '$MAN/${corpus}_pertu_warm.tsv' --cpus '$cpus' --threads '$workers' --warmup 2 --reps '$reps' --label '${tag}' $drv_extra
    # Perf stat over perf_reps warm passes (captures both server and client on pinned CPUs)
    python3 '$BASE/perf_wrap.py' '$cpus' '${tag}_x${perf_reps}' '$OUT/perf_${tag}.json' \
      '$BIN/wf_warm_driver' --sock \"\$SOCK\" --cmd-file '$MAN/${corpus}_pertu_warm.tsv' --cpus '$cpus' --threads '$workers' --warmup 0 --reps '$perf_reps' --label '${tag}_p' $drv_extra
    '$BIN/wf_warm_driver' --sock \"\$SOCK\" --stop
    wait \$SPID
    trap - EXIT
    rm -f \"\$READY\"
    cat \"\$STATS\"
    # Verify 100% SHA-256 .o parity vs stock cold buster-wf-cc!
    (cd '$SHM/${corpus}_warm' && LC_ALL=C ls -1 *.o | xargs sha256sum | sed 's|  |  ${corpus}/|') > '$OUT/sha_${tag}.txt'
    grep ' ${corpus}/' '$REF' > '$OUT/ref_${corpus}.txt'
    diff -u '$OUT/ref_${corpus}.txt' '$OUT/sha_${tag}.txt'
    echo \"PARITY_PASS ${tag} \$(wc -l < '$OUT/sha_${tag}.txt')\"
  " | tee -a "$LOG"
}

# Part A.4b: Real spawned freestanding wf_client_nostdlib per TU -> persistent warm wf_server_proto
run_warm_spawn() {
  local tag="$1" corpus="$2" cpus="$3" workers="$4" reps="$5" perf_reps="$6" srv_extra="${7:-}"
  "$BASE/run_locked.sh" "a4b_${tag}" 180 bash -c "
    set -euo pipefail
    SOCK='@wf_srv_${tag}_$$'
    READY='/dev/shm/wf_srv_ready_$$.txt'
    STATS='$OUT/stats_${tag}.tsv'
    rm -f \"\$READY\" \"\$STATS\"
    rm -rf '$SHM/${corpus}_cli' && mkdir -p '$SHM/${corpus}_cli'
    '$BIN/wf_server_proto' --sock \"\$SOCK\" --workers '$workers' --cpus '$cpus' --ready \"\$READY\" --stats \"\$STATS\" $srv_extra &
    SPID=\$!
    trap 'kill -TERM \$SPID 2>/dev/null || true; wait \$SPID 2>/dev/null || true; rm -f \"\$READY\"' EXIT
    for i in \$(seq 1 300); do [ -f \"\$READY\" ] && break; sleep 0.01; done
    export WF_SOCK=\"\$SOCK\"
    # Warm up server preamble pool once before timed reps
    '$BIN/jobrunner' --cmd-file '$MAN/${corpus}_pertu_cli.tsv' -j '$workers' --cpus '$cpus' --warmup 1 --reps '$reps' --label '${tag}'
    python3 '$BASE/perf_wrap.py' '$cpus' '${tag}_x${perf_reps}' '$OUT/perf_${tag}.json' \
      '$BIN/jobrunner' --cmd-file '$MAN/${corpus}_pertu_cli.tsv' -j '$workers' --cpus '$cpus' --warmup 0 --reps '$perf_reps' --label '${tag}_p'
    '$BIN/wf_warm_driver' --sock \"\$SOCK\" --stop
    wait \$SPID
    trap - EXIT
    rm -f \"\$READY\"
    cat \"\$STATS\"
    (cd '$SHM/${corpus}_cli' && LC_ALL=C ls -1 *.o | xargs sha256sum | sed 's|  |  ${corpus}/|') > '$OUT/sha_${tag}.txt'
    grep ' ${corpus}/' '$REF' > '$OUT/ref_${corpus}.txt'
    diff -u '$OUT/ref_${corpus}.txt' '$OUT/sha_${tag}.txt'
    echo \"PARITY_PASS ${tag} \$(wc -l < '$OUT/sha_${tag}.txt')\"
  " | tee -a "$LOG"
}

# === A.4a: Persistent warm server + persistent Unix socket (zero client spawn) ===
run_warm_inproc "a4a_musl_1c"       "musl"    "2"   1 7 3 ""
run_warm_inproc "a4a_musl_1c_statx" "musl"    "2"   1 7 3 "--statx"
run_warm_inproc "a4a_lua_1c"        "lua"     "2"   1 9 5 ""
run_warm_inproc "a4a_lua_1c_statx"  "lua"     "2"   1 9 5 "--statx"
run_warm_inproc "a4a_ctest_1c"      "ctest"   "2"   1 9 5 ""
run_warm_inproc "a4a_ctest_1c_statx" "ctest"  "2"   1 9 5 "--statx"
run_warm_inproc "a4a_sqlite3_1c"    "sqlite3" "2"   1 9 3 ""
run_warm_inproc "a4a_raddbg_1c"     "raddbg"  "2"   1 7 3 ""

# 8-core (CPUs 0-7): dynamic work-stealing AND static sharding
run_warm_inproc "a4a_musl_8c_dyn"    "musl"   "0-7" 8 9 5 ""
run_warm_inproc "a4a_musl_8c_static" "musl"   "0-7" 8 9 5 "--static-shard"
run_warm_inproc "a4a_musl_8c_statx"  "musl"   "0-7" 8 9 5 "--statx"
run_warm_inproc "a4a_lua_8c_dyn"     "lua"    "0-7" 8 9 5 ""
run_warm_inproc "a4a_ctest_8c_dyn"   "ctest"  "0-7" 8 9 5 ""

# === A.4b: Persistent warm server + spawned freestanding wf_client_nostdlib per TU ===
run_warm_spawn "a4b_musl_1c_cli"    "musl"    "2"   1 5 2 ""
run_warm_spawn "a4b_lua_1c_cli"     "lua"     "2"   1 9 3 ""
run_warm_spawn "a4b_ctest_1c_cli"   "ctest"   "2"   1 9 3 ""
run_warm_spawn "a4b_sqlite3_1c_cli" "sqlite3" "2"   1 7 3 ""
run_warm_spawn "a4b_raddbg_1c_cli"  "raddbg"  "2"   1 5 2 ""
run_warm_spawn "a4b_musl_8c_cli"    "musl"    "0-7" 8 7 3 ""
run_warm_spawn "a4b_lua_8c_cli"     "lua"     "0-7" 8 9 5 ""
run_warm_spawn "a4b_ctest_8c_cli"   "ctest"   "0-7" 8 9 5 ""

# === A.4c: perf record throttle check (PERF_RECORD_THROTTLE == 0) ===
"$BASE/run_locked.sh" "a4c_perf_record_throttle" 90 bash -c "
  set -euo pipefail
  SOCK='@wf_srv_rec_$$'
  READY='/dev/shm/wf_srv_rec_ready_$$.txt'
  rm -f \"\$READY\" '$OUT/perf_musl_8c.data'
  '$BIN/wf_server_proto' --sock \"\$SOCK\" --workers 8 --cpus 0-7 --ready \"\$READY\" &
  SPID=\$!
  trap 'kill -TERM \$SPID 2>/dev/null || true; wait \$SPID 2>/dev/null || true; rm -f \"\$READY\"' EXIT
  for i in \$(seq 1 300); do [ -f \"\$READY\" ] && break; sleep 0.01; done
  '$BIN/wf_warm_driver' --sock \"\$SOCK\" --cmd-file '$MAN/musl_pertu_warm.tsv' --cpus 0-7 --threads 8 --warmup 1 --reps 1 --label rec_warm >/dev/null
  perf record -C 0-7 -c 500000 -e cycles:u,cycles:k -o '$OUT/perf_musl_8c.data' -- \
    '$BIN/wf_warm_driver' --sock \"\$SOCK\" --cmd-file '$MAN/musl_pertu_warm.tsv' --cpus 0-7 --threads 8 --warmup 0 --reps 10 --label rec_10 >/dev/null
  '$BIN/wf_warm_driver' --sock \"\$SOCK\" --stop
  wait \$SPID
  trap - EXIT
  rm -f \"\$READY\"
  THROTTLE=\$(perf report -D -i '$OUT/perf_musl_8c.data' 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
  echo \"PERF_RECORD_THROTTLE=\$THROTTLE\"
  test \"\$THROTTLE\" -eq 0
  perf report --stdio --no-children -i '$OUT/perf_musl_8c.data' 2>/dev/null | head -n 60 > '$OUT/perf_musl_8c_top.txt'
  rm -f '$OUT/perf_musl_8c.data'
" | tee -a "$LOG"
