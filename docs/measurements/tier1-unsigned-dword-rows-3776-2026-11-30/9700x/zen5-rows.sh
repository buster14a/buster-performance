#!/bin/bash
# buster#3776: bake this change's znver5 build (linked in a cloud container) and measure the Zen 5 rows without values
# (vcvtusi2ss/sd from a dword in memory, the kinds Tier 1's folded unsigned dword load emits), pinned to CPU 2 under
# the 9700X lock, in one hold.
set -u
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3776 EXCLUSIVE_TITLE="GitHub issue #3776" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3776
~/buster-fast-bench/exclusive.sh bash -c '
    ./head/compiler.link bake-tables head/compiler && chmod +x head/compiler || { echo "bake failed"; exit 1; }
    sha256sum head/compiler.link head/compiler
    taskset -c 2 ./head/compiler measure-x86-zen5 --missing --table > zen5-missing-table.txt 2> zen5-missing-table.err
    echo "measure status $?"
' > zen5-run.log 2>&1
echo "done $?" >> zen5-run.log
