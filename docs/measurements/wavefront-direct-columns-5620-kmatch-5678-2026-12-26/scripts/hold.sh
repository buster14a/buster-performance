#!/usr/bin/env bash
# One short build, verification, profile, or interleaved comparison per lock.
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/.."
mkdir -p bin out logs
label=$1
shift
issue=5620
case "$label" in *match*) issue=5678 ;; esac
export EXCLUSIVE_OWNER=codex-$issue
export EXCLUSIVE_TITLE="Wavefront #$issue boundary measurement ($label)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/$issue
# Keep wait messages (which can identify other sessions) out of the evidence.
if ~/buster-fast-bench/exclusive.sh timeout -k 5 100 taskset -c 2 bash scripts/job.sh "$@" \
  >"logs/$label.log" 2>"bin/$label.stderr"; then status=0; else status=$?; fi
sed -n '/^exclusive.sh: settle:/p; /^exclusive.sh: other processes busy/{p; :more; n; /^[[:space:]]*[0-9]/ {p; b more;};}' "bin/$label.stderr" >>"logs/$label.log"
echo "exit=$status" >>"logs/$label.log"
cat "logs/$label.log"
exit "$status"
