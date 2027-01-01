#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# Reviewed 9700X (benchpress) Pad-0 Counts Orchestrator for buster#7195 (Step 1 of #7187).
#
# RULES ENFORCED:
#   1. EVERY individual job takes its own short ~/buster-fast-bench/exclusive.sh hold (NEVER wraps a series).
#   2. ALL M cycles of each (series, workload, group) execute in ONE single wf_count_driver invocation so the
#      exact same 4 fixed non-reflink inodes are balanced orthogonally across all M cycles (NO partial splits!).
#   3. NEVER passes --skip-cpu-check on live runs; pins CPU 2 and verifies SMT sibling CPU 10 offline.
#   4. Records lock UTC start/end timestamps, duration, command, full exclusive.sh stderr, and shell exit code
#      for EVERY hold in locks-ledger.tsv (if shell rc != 0 even when run-meta says COMPLETE, mark FAILED!).
#   5. Phase 0a (4x perf stat -vvv --no-scale + BUSTER_SWEEP_PAD_0 env passthrough) runs ahead of ALL counts.
#   6. Phase 0b runs 5 separate CPU-2 pinned per-source census holds; Phase 0c runs independent benchpress
#      preflight (separate series-c-preflight.{tsv,log}); Phase 3 runs separate series-c-postflight.{tsv,log}.
#   7. Canary first: Series A shell across G1..G4 before any larger series.
#   8. Counts are ONE PLACEMENT (pad 0) ONLY — NO speed qualification. Trial D is diagnostic-only (>24 KiB).
set -euo pipefail

STAGE="${STAGE:-$HOME/buster-fast-bench/7195-neon}"
INPUTS="${INPUTS:?Set INPUTS to verified benchpress wavefront inputs root}"
RUN_TAG="${RUN_TAG:-$(date -u +%Y%m%dT%H%M%SZ)}"
OUT_ROOT="${OUT_ROOT:-${STAGE}/runs/${RUN_TAG}}"
EXCL="${HOME}/buster-fast-bench/exclusive.sh"
LINK="https://github.com/buster14a/buster/issues/7195"

DRIVER="${STAGE}/tools/wf_count_driver"
REG="${STAGE}/manifests/known-arms-registry.tsv"
MAN_DIR="${STAGE}/manifests"
CTEST_VER="${STAGE}/tools/wf_c_verify_ctest220.py"
PRE_GEN="${STAGE}/tools/benchpress_preflight_gen.py"
WF_FROZEN="${STAGE}/tools/buster-wf-frozen"
LAUNCHER="${STAGE}/tools/wf_c_launch_timed"

MODE="${1:-dry}" # dry | phase0 | canary | main | main-a | main-b | main-c-tiny | main-c-ctest220 | main-d | postflight

mkdir -p "${OUT_ROOT}"/{locks,sanity,census,preflight,postflight,A,B,A-supp-plain,B-supp-plain,C-tiny,C-ctest220,D-O0,D-O2}
LEDGER="${OUT_ROOT}/locks-ledger.tsv"
if [[ ! -f "$LEDGER" ]]; then
  printf 'hold_id\tutc_start\tutc_end\tdur_s\texit_rc\ttitle\tlog_file\n' > "$LEDGER"
fi

run_hold() {
  local hid="$1"
  local title="$2"
  shift 2
  local logf="${OUT_ROOT}/locks/${hid}.log"
  if [[ "$MODE" == "dry" ]]; then
    printf '[DRY] %s | EXCLUSIVE_OWNER=neon-7195 EXCLUSIVE_TITLE=%q EXCLUSIVE_LINK=%q %s' "$hid" "$title" "$LINK" "$EXCL"
    printf ' %q' "$@"
    printf '\n'
    return 0
  fi
  local t0 t1 s0 s1 dur rc
  t0="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  s0="$(date +%s)"
  set +e
  {
    echo "# hold_id=${hid} utc_start=${t0} title=${title}"
    printf '# cmd:'
    printf ' %q' "$@"
    echo ""
    echo "# host=$(uname -a) cpu2_sib10_online=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo unknown) nmi_watchdog=$(cat /proc/sys/kernel/nmi_watchdog 2>/dev/null || echo unknown)"
    EXCLUSIVE_OWNER="neon-7195" \
    EXCLUSIVE_TITLE="$title" \
    EXCLUSIVE_LINK="$LINK" \
    SOURCE_DATE_EPOCH="1700000000" \
    "$EXCL" "$@"
  } > "$logf" 2>&1
  rc=$?
  set -e
  t1="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  s1="$(date +%s)"
  dur=$((s1 - s0))
  printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$hid" "$t0" "$t1" "$dur" "$rc" "$title" "$logf" >> "$LEDGER"
  echo "[HOLD ${hid}] rc=${rc} dur=${dur}s | ${title}"
  return "$rc"
}

declare -A GRP_EXPR=(
  [G1]='{cycles:u,cycles:k,instructions:u,ex_ret_brn:u,ex_ret_brn_misp:u},page-faults,minor-faults'
  [G2]='{ic_tag_hit_miss.instruction_cache_miss:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u,op_cache_hit_miss.op_cache_miss:u,op_cache_hit_miss.all_op_cache_accesses:u}'
  [G3]='{l2_cache_req_stat.ic_access_in_l2:u,l2_cache_req_stat.ic_hit_in_l2:u,l2_cache_req_stat.dc_access_in_l2:u,l2_cache_req_stat.dc_hit_in_l2:u,l2_cache_req_stat.ic_dc_miss_in_l2:u}'
  [G4]='{ex_ret_ops:u,instructions:u,cycles:u}'
)

run_phase0() {
  # Phase 0a: 4 separate perf stat -vvv --no-scale attribute + strictly clean test-env passthrough holds
  for g in G1 G2 G3 G4; do
    run_hold "0a-attr-${g}" "buster #7195 perf_event_attr sanity ${g}" \
      bash -c "env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 BUSTER_SWEEP_PAD_0=xxxxxxxx taskset -c 2 /usr/bin/perf stat -vvv --no-scale -e '${GRP_EXPR[$g]}' -- /usr/bin/env > '${OUT_ROOT}/sanity/perf-attr-${g}.log' 2>&1"
  done
  # Direct env baseline (without perf) for exact diff vs inside perf
  run_hold "0a-env-ref" "buster #7195 direct env passthrough reference" \
    bash -c "env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 BUSTER_SWEEP_PAD_0=xxxxxxxx taskset -c 2 /usr/bin/env > '${OUT_ROOT}/sanity/direct-env.log' 2>&1"

  # Phase 0b: 5 separate CPU-2 pinned per-source token census holds
  run_hold "0b-census-sqlite3-sweep-o0" "buster #7195 census sqlite3 sweep O0" \
    bash -c "SOURCE_DATE_EPOCH=1700000000 taskset -c 2 '${WF_FROZEN}' --census --no-write -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I'${INPUTS}/corpus/sqlite' '${INPUTS}/corpus/sqlite/sqlite3.c' > '${OUT_ROOT}/census/sqlite3-sweep-o0.txt'"
  run_hold "0b-census-sqlite3-plain-o0" "buster #7195 census sqlite3 plain O0" \
    bash -c "SOURCE_DATE_EPOCH=1700000000 taskset -c 2 '${WF_FROZEN}' --census --no-write -w -c -I'${INPUTS}/corpus/sqlite' '${INPUTS}/corpus/sqlite/sqlite3.c' > '${OUT_ROOT}/census/sqlite3-plain-o0.txt'"
  run_hold "0b-census-shell-o0" "buster #7195 census shell O0" \
    bash -c "SOURCE_DATE_EPOCH=1700000000 taskset -c 2 '${WF_FROZEN}' --census --no-write -w -c -I'${INPUTS}/corpus/sqlite' '${INPUTS}/corpus/sqlite/shell.c' > '${OUT_ROOT}/census/shell-o0.txt'"
  run_hold "0b-census-sqlite3-sweep-o2" "buster #7195 census sqlite3 sweep O2 predefs" \
    bash -c "SOURCE_DATE_EPOCH=1700000000 taskset -c 2 '${WF_FROZEN}' --census --no-write -w -c -D__SPMD_C__=1 -U__NO_INLINE__ -D__OPTIMIZE__=1 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I'${INPUTS}/corpus/sqlite' '${INPUTS}/corpus/sqlite/sqlite3.c' > '${OUT_ROOT}/census/sqlite3-sweep-o2.txt'"
  run_hold "0b-census-shell-o2" "buster #7195 census shell O2 predefs" \
    bash -c "SOURCE_DATE_EPOCH=1700000000 taskset -c 2 '${WF_FROZEN}' --census --no-write -w -c -D__SPMD_C__=1 -U__NO_INLINE__ -D__OPTIMIZE__=1 -I'${INPUTS}/corpus/sqlite' '${INPUTS}/corpus/sqlite/shell.c' > '${OUT_ROOT}/census/shell-o2.txt'"

  # Phase 0c: Independent benchpress preflight & 12-manifest generation (writes separate series-c-preflight.{tsv,log})
  run_hold "0c-preflight-gen" "buster #7195 benchpress preflight and 12 manifests" \
    python3 "$PRE_GEN" --stage-dir "$STAGE" --inputs-root "$INPUTS" --run-dir "$OUT_ROOT"
}

run_canary() {
  # Canary: small valid Series A shell across G1..G4 (ALL M=4 cycles in ONE invocation per group)
  for g in G1 G2 G3 G4; do
    run_hold "1-canary-A-shell-${g}" "buster #7195 canary A shell ${g} all M=4" \
      "$DRIVER" --manifest "${MAN_DIR}/series-a-shell.manifest" --arm-registry "$REG" \
      --group "$g" --out-dir "${OUT_ROOT}/A" --cpu 2 --work-base /dev/shm --cycle-start 0 --cycle-count 4 || true
  done
}

run_main_a() {
  local groups_csv="${COUNT_GROUPS:-G1,G2,G3,G4}"
  IFS=, read -r -a GRPS <<< "$groups_csv"
  # Series A sqlite3 (M=4 in 1 invocation)
  for g in "${GRPS[@]}"; do
    run_hold "2-A-sqlite3-${g}" "buster #7195 A sqlite3 ${g} all M=4" \
      "$DRIVER" --manifest "${MAN_DIR}/series-a-sqlite3.manifest" --arm-registry "$REG" \
      --group "$g" --out-dir "${OUT_ROOT}/A" --cpu 2 --work-base /dev/shm --cycle-start 0 --cycle-count 4 || true
  done
  # Supplemental Series A plain SQLite (G1 only, M=4 in 1 invocation)
  if [[ "${SKIP_SUPP:-0}" != "1" ]]; then
    run_hold "2-A-supp-plain-G1" "buster #7195 A-supp-plain sqlite3-plain G1 all M=4" \
      "$DRIVER" --manifest "${MAN_DIR}/series-a-supp-plain-sqlite3-plain.manifest" --arm-registry "$REG" \
      --group G1 --out-dir "${OUT_ROOT}/A-supp-plain" --cpu 2 --work-base /dev/shm --cycle-start 0 --cycle-count 4 || true
  fi
}

run_main_b() {
  local groups_csv="${COUNT_GROUPS:-G1,G2,G3,G4}"
  IFS=, read -r -a GRPS <<< "$groups_csv"
  # Series B sqlite3 & shell (M=4 in 1 invocation each)
  for wl in shell sqlite3; do
    for g in "${GRPS[@]}"; do
      run_hold "2-B-${wl}-${g}" "buster #7195 B ${wl} ${g} all M=4" \
        "$DRIVER" --manifest "${MAN_DIR}/series-b-${wl}.manifest" --arm-registry "$REG" \
        --group "$g" --out-dir "${OUT_ROOT}/B" --cpu 2 --work-base /dev/shm --cycle-start 0 --cycle-count 4 || true
    done
  done
  # Supplemental Series B plain SQLite (G1 only, M=4 in 1 invocation)
  if [[ "${SKIP_SUPP:-0}" != "1" ]]; then
    run_hold "2-B-supp-plain-G1" "buster #7195 B-supp-plain sqlite3-plain G1 all M=4" \
      "$DRIVER" --manifest "${MAN_DIR}/series-b-supp-plain-sqlite3-plain.manifest" --arm-registry "$REG" \
      --group G1 --out-dir "${OUT_ROOT}/B-supp-plain" --cpu 2 --work-base /dev/shm --cycle-start 0 --cycle-count 4 || true
  fi
}

run_main_c_tiny() {
  local groups_csv="${COUNT_GROUPS:-G1,G2,G3,G4}"
  IFS=, read -r -a GRPS <<< "$groups_csv"
  # Series C-tiny (M=4 in 1 invocation each; plain default NO -O; out_state=new)
  for g in "${GRPS[@]}"; do
    run_hold "2-C-tiny-${g}" "buster #7195 C-tiny ${g} all M=4" \
      "$DRIVER" --manifest "${MAN_DIR}/series-c-tiny-tiny.manifest" --arm-registry "$REG" \
      --group "$g" --out-dir "${OUT_ROOT}/C-tiny" --cpu 2 --work-base /dev/shm --cycle-start 0 --cycle-count 4 || true
  done
}

run_main_c_ctest220() {
  local groups_csv="${COUNT_GROUPS:-G1,G2,G3,G4}"
  IFS=, read -r -a GRPS <<< "$groups_csv"
  # Series C-ctest220 (M=4 in 1 invocation each; plain default NO -O; out_state=new)
  for g in "${GRPS[@]}"; do
    run_hold "2-C-ctest220-${g}" "buster #7195 C-ctest220 ${g} all M=4" \
      "$DRIVER" --manifest "${MAN_DIR}/series-c-ctest220-ctest220.manifest" --arm-registry "$REG" \
      --group "$g" --out-dir "${OUT_ROOT}/C-ctest220" --cpu 2 --work-base /dev/shm --cycle-start 0 --cycle-count 4 || true
  done
}

run_main_d() {
  local groups_csv="${COUNT_GROUPS:-G1,G2,G3,G4}"
  IFS=, read -r -a GRPS <<< "$groups_csv"
  # Series D-O0 & D-O2 sqlite3 & shell (M=8 in 1 invocation each; DIAGNOSTIC ONLY)
  for lvl in D-O0 D-O2; do
    ll="$(echo "$lvl" | tr '[:upper:]' '[:lower:]')"
    for wl in shell sqlite3; do
      for g in "${GRPS[@]}"; do
        run_hold "2-${lvl}-${wl}-${g}" "buster #7195 ${lvl} ${wl} ${g} all M=8 diag" \
          "$DRIVER" --manifest "${MAN_DIR}/series-${ll}-${wl}.manifest" --arm-registry "$REG" \
          --group "$g" --out-dir "${OUT_ROOT}/${lvl}" --cpu 2 --work-base /dev/shm --cycle-start 0 --cycle-count 8 || true
      done
    done
  done
}

run_main() {
  run_main_a
  run_main_b
  run_main_c_tiny
  run_main_c_ctest220
  run_main_d
}

run_postflight() {
  local list_path="${MAN_DIR}/ctest220-benchpress-pinned.list"
  local list_sha
  list_sha="$(sha256sum "$list_path" | awk '{print $1}')"
  run_hold "3-postflight-C" "buster #7195 Series-C mandatory postflight verify" \
    python3 "$CTEST_VER" --phase postflight --arm-registry "$REG" --launcher "$LAUNCHER" \
    --list "$list_path" --expect-list-sha256 "$list_sha" --tiny "${STAGE}/inputs/tiny_int_x.c" \
    --bins-dir "${STAGE}/bins_c" \
    --out-tsv "${OUT_ROOT}/postflight/series-c-postflight.tsv" \
    --out-log "${OUT_ROOT}/postflight/series-c-postflight.log" \
    --skip-fault-suite
}

case "$MODE" in
  dry)
    run_phase0; run_canary; run_main; run_postflight ;;
  phase0)
    run_phase0 ;;
  canary)
    run_canary ;;
  main)
    run_main ;;
  main-a)
    run_main_a ;;
  main-b)
    run_main_b ;;
  main-c-tiny)
    run_main_c_tiny ;;
  main-c-ctest220)
    run_main_c_ctest220 ;;
  main-d)
    run_main_d ;;
  postflight)
    run_postflight ;;
  *)
    echo "usage: $0 dry|phase0|canary|main|main-a|main-b|main-c-tiny|main-c-ctest220|main-d|postflight" >&2; exit 2 ;;
esac
