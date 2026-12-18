#!/usr/bin/env bash
set -euo pipefail
TAG="$1"
TMO="$2"
shift 2
BASE="$HOME/buster-fast-bench/census-5249-warm-stack"
LOG="$BASE/out/lock_${TAG}.log"
mkdir -p "$BASE/out"

EXCLUSIVE_OWNER="ag-census-5249" \
EXCLUSIVE_TITLE="Warm stack pre-build census #5249/#5280/#5281 (${TAG})" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5249" \
~/buster-fast-bench/exclusive.sh timeout -k 5 "$TMO" bash -c '
  LOG="$1"; TAG="$2"; shift 2
  {
    echo "=== RUN ${TAG} BEGIN $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    echo "--- BEFORE loadavg ---"
    cat /proc/loadavg
    echo "--- BEFORE ps ---"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
    echo "--- BEFORE vmstat thp ---"
    grep -E "thp_fault_alloc|thp_fault_fallback|thp_collapse_alloc" /proc/vmstat
    echo "--- CMD ---"
    printf "%q " "$@"
    echo ""
  } > "$LOG"
  set +e
  "$@"
  RC=$?
  set -e
  {
    echo "--- EXIT ${RC} ---"
    echo "--- AFTER loadavg ---"
    cat /proc/loadavg
    echo "--- AFTER ps ---"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
    echo "--- AFTER vmstat thp ---"
    grep -E "thp_fault_alloc|thp_fault_fallback|thp_collapse_alloc" /proc/vmstat
    echo "=== RUN ${TAG} END $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  } >> "$LOG"
  exit "$RC"
' _ "$LOG" "$TAG" "$@" 2> >(tee -a "$LOG.exclusive_stderr" >&2)
