#!/usr/bin/env bash
set -euo pipefail
cd "$HOME/buster-fast-bench/5965-agy"
run() {
  local n="$1"; shift
  echo "$(date -u +%T) START $n"
  "$@" > "out/$n.log" 2>&1
  echo "$(date -u +%T) DONE  $n"
}
run build        scripts/lock.sh scripts/build.sh
run stage_inputs scripts/stage_inputs.sh
run objid-cc     scripts/lock.sh scripts/objid.sh buster-wf-cc
run objid-wf     scripts/lock.sh scripts/objid.sh buster-wf
run optid        scripts/lock.sh scripts/optid.sh
echo "$(date -u +%T) ALL PREP DONE"
