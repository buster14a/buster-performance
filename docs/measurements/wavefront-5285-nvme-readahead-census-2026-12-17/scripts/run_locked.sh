#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5285-nvme"
LOG="$BASE/raw/exclusive_holds.log"
LABEL="$1"
shift
export EXCLUSIVE_OWNER="agy-5285"
export EXCLUSIVE_TITLE="Wavefront #5285: NVMe readahead pre-build census"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5285"
TMPOUT=$(mktemp "$BASE/logs/hold_out.XXXXXX")
TMPERR=$(mktemp "$BASE/logs/hold_err.XXXXXX")
trap 'rm -f "$TMPOUT" "$TMPERR"' EXIT
rc=0
"$HOME/buster-fast-bench/exclusive.sh" bash -c '
  LABEL="$1"; LOG="$2"; shift 2
  {
    echo "=== HOLD START: $LABEL @ $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    echo "BEFORE loadavg: $(cat /proc/loadavg)"
    echo "BEFORE ps:"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } >> "$LOG"
  rc_in=0
  "$@" || rc_in=$?
  {
    echo "AFTER loadavg: $(cat /proc/loadavg)"
    echo "AFTER ps:"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
    echo "=== HOLD END: $LABEL rc=$rc_in @ $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  } >> "$LOG"
  exit $rc_in
' _ "$LABEL" "$LOG" "$@" >"$TMPOUT" 2>"$TMPERR" || rc=$?
if grep -q "^exclusive\.sh:" "$TMPERR" 2>/dev/null; then
  {
    echo "EXCLUSIVE_STDERR ($LABEL):"
    grep "^exclusive\.sh:" "$TMPERR"
  } >> "$LOG"
fi
cat "$TMPOUT"
grep -v "^exclusive\.sh:" "$TMPERR" >&2 || true
exit $rc
