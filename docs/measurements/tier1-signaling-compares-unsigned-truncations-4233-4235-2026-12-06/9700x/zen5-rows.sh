#!/bin/bash
# buster#4233 and buster#4235: bake this change's znver5 build (linked in a cloud container whose Xeon can't run it)
# and measure the Zen 5 rows without values (comiss/comisd and their VEX forms, fcomip, vcvttss2usi/vcvttsd2usi to a
# qword), pinned to CPU 2 under the 9700X lock, in one hold.
set -u
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-4233 EXCLUSIVE_TITLE="buster#4233 and #4235: Zen 5 rows" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4233
~/buster-fast-bench/exclusive.sh bash -c '
    ./head/compiler.link bake-tables head/compiler && chmod +x head/compiler || { echo "bake failed"; exit 1; }
    sha256sum head/compiler.link head/compiler
    taskset -c 2 ./head/compiler measure-x86-zen5 --missing --table > zen5-missing-table.txt 2> zen5-missing-table.err
    echo "measure status $?"
' > zen5-run.log 2>&1
echo "done $?" >> zen5-run.log
