#!/bin/bash
# chain15.sh: the head without its start order lines (ghead12u: tier0_scan_tables and what it calls out of line in
# .text) against the head (ghead12), with fresh copies every round, 15 rounds.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain15.status
export EXCLUSIVE_OWNER=claude-epic-3450 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3450
{
    git -C tree-c checkout -q -- . && git -C tree-c checkout -q --detach "$(cat base.commit)" && git -C tree-c apply "$PWD/v12.patch" &&
    git -C tree-c checkout -q -- cmake/BusterStartOrder.txt &&
    python3 gate_patch.py tree-c/src/buster/compiler/typed_stream.c &&
    (cd tree-c && ~/buster-fast-bench/exclusive.sh timeout -k 5 560 ./build.sh --config Release) &&
    cp tree-c/build/compiler compiler-ghead12u && sha256sum compiler-ghead12u > compiler-ghead12u.sha256 &&
    nm -n tree-c/build/compiler | grep -E " tier0_validate_accepts| tier0_scan_| tier0_preserve_valid| tier0_validate_tables" > compiler-ghead12u.nm && echo ok > mk-ghead12u.status
} > mk-ghead12u.log 2>&1
if [ "$(cat mk-ghead12u.status 2>/dev/null)" = ok ]; then
    ./tgate2.sh t23 15 ghead12 ghead12u
    python3 tgate_table.py t23 ghead12 ghead12u > t23.md; python3 rest_table.py t23 ghead12 ghead12u > t23-rest.md; python3 all_ratio.py t23 ghead12 ghead12u > t23-all.md
fi
echo done > chain15.status
