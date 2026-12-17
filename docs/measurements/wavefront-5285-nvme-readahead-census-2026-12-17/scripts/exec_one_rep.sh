#!/usr/bin/env bash
set -euo pipefail
EVICT="$1"
RUN="$2"
WFCC="$3"
FLIST="$4"
CSTATE="$5"
TCPUS="$6"
PJSON="$7"
RMODE="$8"
CWD="$9"
NEXTRA="${10}"
shift 10
EXTRA=()
for ((i=0; i<NEXTRA; i++)); do
  EXTRA+=("$1")
  shift
done
if [ "$CSTATE" = "warm" ]; then
  "$EVICT" --list "$FLIST" --warm
else
  "$EVICT" --list "$FLIST" --evict
fi
exec taskset -c "$TCPUS" perf stat -j -e cycles:u,cycles:k,major-faults,minor-faults -o "$PJSON" -- \
  "$RUN" --mode "$RMODE" --main-cpu 2 --cwd "$CWD" "${EXTRA[@]}" -- "$WFCC" "$@"
