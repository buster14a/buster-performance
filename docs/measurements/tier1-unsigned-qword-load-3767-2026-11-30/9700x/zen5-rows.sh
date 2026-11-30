#!/bin/bash
# buster#3767: bake this change's znver5 build (linked in a cloud container whose Xeon can't run it) and measure the
# Zen 5 rows without values (the folded vcvtusi2ss/sd memory kinds), pinned to CPU 2 under the 9700X lock, in one hold.
set -u
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3767 EXCLUSIVE_TITLE="GitHub issue #3767" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3767
~/buster-fast-bench/exclusive.sh bash -c '
    ./head/compiler.link bake-tables head/compiler && chmod +x head/compiler || { echo "bake failed"; exit 1; }
    sha256sum head/compiler.link head/compiler
    taskset -c 2 ./head/compiler measure-x86-zen5 --missing --table > zen5-missing-table.txt 2> zen5-missing-table.err
    echo "measure status $?"
' > zen5-run.log 2>&1
echo "done $?" >> zen5-run.log
