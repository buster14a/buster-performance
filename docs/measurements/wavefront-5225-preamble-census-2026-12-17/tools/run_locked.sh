#!/usr/bin/env bash
set -euo pipefail
LABEL="$1"
LOG="$2"
shift 2
mkdir -p "$(dirname "$LOG")"
{
  echo "=== RUN_LOCKED_START label=$LABEL ts=$(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
} >> "$LOG"
EXCLUSIVE_OWNER="agy-census-5225" \
EXCLUSIVE_TITLE="Wavefront #5225/#5216/#5272/#5273 pre-build census ($LABEL)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5225" \
~/buster-fast-bench/exclusive.sh timeout -k 5 300 bash -c '
  set -euo pipefail
  LOG="$1"
  shift
  CPU10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ERR)
  GOV2=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ERR)
  if [ "$CPU10" != "0" ] || [ "$GOV2" != "performance" ]; then
    echo "ENV_CHECK_FAIL cpu10=$CPU10 gov2=$GOV2" >&2
    exit 99
  fi
  {
    echo "--- BEFORE host=$(uname -n) cpu10=$CPU10 gov2=$GOV2 loadavg=$(cat /proc/loadavg) ---"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
  } >> "$LOG"
  set +e
  "$@"
  RC=$?
  set -e
  {
    echo "--- AFTER rc=$RC loadavg=$(cat /proc/loadavg) ---"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
    echo "=== RUN_LOCKED_END rc=$RC ts=$(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  } >> "$LOG"
  exit $RC
' _ "$LOG" "$@" 2>> "$LOG"
