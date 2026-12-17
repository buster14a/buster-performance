#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/5319-agy"
REPO="$BASE/repo"
OUT="$BASE/out"
source "$BASE/scripts/corp.sh"
WFCC="$REPO/build/buster-wf-cc"
WF="$REPO/build/buster-wf"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"

{
  log_load "run0_start"
  echo "=== host ==="
  uname -a
  lscpu | grep -E 'Model name|Architecture|CPU\(s\)|Thread|Core|L1|L2|L3'
  echo "=== cpu2 ==="
  cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list 2>/dev/null || true
  cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || true
  cat /sys/devices/system/cpu/cpufreq/boost 2>/dev/null || true
  echo "=== THP ==="
  echo "enabled: $(cat /sys/kernel/mm/transparent_hugepage/enabled)"
  echo "defrag: $(cat /sys/kernel/mm/transparent_hugepage/defrag)"
  for f in /sys/kernel/mm/transparent_hugepage/hugepages-*/enabled; do
    [ -e "$f" ] && echo "$(basename "$(dirname "$f")"): $(cat "$f")"
  done
  echo "=== toolchain & commit ==="
  cat "$BASE/COMMIT"
  "$CLANG" --version | head -n 2
  sha256sum "$WFCC" "$WF" "$REPO/build/compiler" "$REPO/build/wf_bench"
  echo "=== hot symbols buster-wf-cc ==="
  nm -nS "$WFCC" | grep -E ' wf_(lex_tile_core|intern_tile|intern_batch_t1|pp_expand|structure_tile|lower_tile|lower_function_body|eval_expr|compile_memory)\b' || true
  echo "=== hot symbols buster-wf ==="
  nm -nS "$WF" | grep -E ' wf_(lex_tile_core|intern_tile|intern_batch_t1|pp_expand|structure_tile|lower_tile|lower_function_body|eval_expr|compile_memory)\b' || true
} > "$OUT/provenance.txt"

TMP="/dev/shm/wf5319_sha"
rm -rf "$TMP"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

{
  log_load "sha_check_start"
  all_ok=1
  for c in sqlite raddbg radbin lnk lua musl; do
    echo "=== corpus: $c ==="
    for T in "${TARGETS[@]}"; do
      tdir="$TMP/$c/T$T"
      args_cc_for "$c" "$tdir"
      (cd "$RUNDIR" && "$WFCC" --tile-target "$T" "${ARGS[@]}")
      (cd "$RUNDIR" && find . -maxdepth 1 -name '*.o' -print0 | LC_ALL=C sort -z | xargs -0 sha256sum) > "$TMP/$c/T${T}.sha256"
    done
    base_sha="$TMP/$c/T49152.sha256"
    n_files=$(wc -l < "$base_sha")
    base_digest=$(sha256sum "$base_sha" | awk '{print $1}')
    echo "  T49152: files=$n_files manifest_sha256=$base_digest"
    if [ "$n_files" -eq 1 ]; then
      echo "  object_sha256: $(cat "$base_sha")"
    fi
    for T in 24576 16384 8192 4096 2048; do
      if diff -u "$base_sha" "$TMP/$c/T${T}.sha256" > "$TMP/$c/diff_${T}.txt"; then
        echo "  T$T: IDENTICAL ($n_files/$n_files .o)"
      else
        echo "  T$T: DIVERGENCE DETECTED!"
        head -n 30 "$TMP/$c/diff_${T}.txt"
        all_ok=0
      fi
    done
  done

  echo "=== pp_tmpl.c sweep across {2048..49152} ==="
  mkdir -p "$TMP/pp_tmpl"
  for T in "${TARGETS[@]}"; do
    "$WFCC" --tile-target "$T" -w -c "$REPO/tests/wavefront/values/pp_tmpl.c" -o "$TMP/pp_tmpl/T${T}.o"
  done
  sha256sum "$TMP/pp_tmpl"/T*.o
  pbase=$(sha256sum "$TMP/pp_tmpl/T49152.o" | awk '{print $1}')
  for T in 24576 16384 8192 4096 2048; do
    pt=$(sha256sum "$TMP/pp_tmpl/T${T}.o" | awk '{print $1}')
    if [ "$pt" != "$pbase" ]; then
      echo "  pp_tmpl T$T DIVERGED!"
      all_ok=0
    fi
  done

  echo "=== tests/wavefront/values/check.sh (includes pp_tmpl.c T=16..80) ==="
  (cd "$REPO" && CC="$CLANG" bash tests/wavefront/values/check.sh "$WFCC")

  echo "=== BIT_IDENTITY_ALL_OK=$all_ok ==="
  log_load "sha_check_end"
  [ "$all_ok" -eq 1 ]
} | tee "$OUT/bit_identity.txt"
