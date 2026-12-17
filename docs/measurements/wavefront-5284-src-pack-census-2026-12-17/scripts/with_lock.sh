#!/usr/bin/env bash
set -euo pipefail
LABEL="$1"
TMO="$2"
shift 2
EXCLUSIVE_OWNER=agy-census-5284 \
EXCLUSIVE_TITLE="Census #5284: $LABEL" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5284" \
~/buster-fast-bench/exclusive.sh timeout -k 5 "$TMO" bash -ec '
  printf "[pre] label=%s cpu2_sib10=%s utc=%s load=%s\n" \
    "$1" "$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?)" \
    "$(date -u +%T)" "$(cut -d" " -f1-3 /proc/loadavg)" >&2
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6 >&2
  shift
  set +e
  taskset -c 2 "$@"
  rc=$?
  set -e
  printf "[post] utc=%s load=%s rc=%d\n" "$(date -u +%T)" "$(cut -d" " -f1-3 /proc/loadavg)" "$rc" >&2
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6 >&2
  exit "$rc"
' -- "$LABEL" "$@"
