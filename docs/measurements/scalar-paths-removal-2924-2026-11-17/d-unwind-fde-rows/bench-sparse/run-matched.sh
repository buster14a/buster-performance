#!/usr/bin/env bash
set -euo pipefail
export EXCLUSIVE_OWNER=Codex-3454-producer
export EXCLUSIVE_TITLE='Compare exact producer unwind and same-binary control'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454#issuecomment-7447771371
export EXCLUSIVE_TITLE
cd "$(dirname -- "$0")"
sha256sum -c hashes.txt > binary-integrity.log 2>&1
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 35 bash -c '
  date -Is >&2
  cat /proc/loadavg >&2
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 >&2
  taskset -c 2 ./measure
  status=$?
  cat /proc/loadavg >&2
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 >&2
  exit "$status"
' > native.csv 2> native.log
