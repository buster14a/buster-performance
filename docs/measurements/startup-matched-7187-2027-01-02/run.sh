#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# On the measurement host only. One invocation, seven complete four-round cycles.
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
test -z "${BUSTER_9700X_HELD:-}"
test "${#PWD}" = 53
mkdir evidence
exec > evidence/run.log 2>&1
sha256sum --quiet -c freeze.sha256
sha256sum freeze.sha256
cleanup() {
    for f in evidence/dirs/*; do
        [[ -f $f ]] || continue
        read -r dir < "$f"
        [[ $dir =~ ^/dev/shm/wf7187-units\.[[:alnum:]]{8}$ ]] || continue
        rm -f -- "$dir"/a0[135]c0[0-3] "$dir/tmp.o"
        rmdir -- "$dir"
    done
}
trap cleanup EXIT
mkdir evidence/dirs evidence/raw evidence/locks
for cycle in {0..6}; do
    export EXCLUSIVE_OWNER=codex-7187-6b38b170
    export EXCLUSIVE_TITLE="Buster #7187 matched singleton trace, cycle $cycle"
    export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/7187
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 4 105 taskset -c 2 bash trace.sh "$cycle" \
        > "evidence/locks/$cycle.outer" 2>&1
    grep -Fxq "complete cycle=$cycle" "evidence/locks/$cycle.log"
    echo "completed cycle $cycle"
done
test "$(find evidence/raw -name '*.script' | wc -l)" = 112
sha256sum --quiet -c freeze.sha256
(cd evidence && sha256sum copies.tsv dirs/* locks/* raw/* > acquired.sha256)
sha256sum evidence/acquired.sha256
echo COMPLETE
