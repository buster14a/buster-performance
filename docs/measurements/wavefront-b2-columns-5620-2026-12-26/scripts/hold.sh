#!/usr/bin/env bash
# One exclusive hold per invocation. wf_bench --sweep run invokes sweep-lock.sh for its own holds.
set -euo pipefail
export LC_ALL=C
export EXCLUSIVE_OWNER=codex-5620-6b2f7b76
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5620
label=$1
export EXCLUSIVE_TITLE="Wavefront #5620 B2 column converter ($label)"
limit=$2
shift 2
mkdir -p logs bin
if "$HOME/buster-fast-bench/exclusive.sh" timeout -k 8 "$limit" bash scripts/run.sh "$@" \
    >"logs/$label.log" 2>"bin/$label.stderr"; then status=0; else status=$?; fi
sed -n '/^exclusive.sh: settle:/p; /^exclusive.sh: other processes busy/{p; :more; n; /^[[:space:]]*[0-9]/ {p; b more;};}' "bin/$label.stderr" >>"logs/$label.log"
echo "exit=$status" >>"logs/$label.log"
tail -20 "logs/$label.log"
exit "$status"
