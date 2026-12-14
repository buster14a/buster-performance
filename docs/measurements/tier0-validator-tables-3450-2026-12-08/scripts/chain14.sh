#!/bin/bash
# chain14.sh: the head with tier0_scan_tables inline in the vector path (ghead12i) against the head (ghead12, where it
# is out of line and named in the start order), with fresh copies every round, 15 rounds. Waits for chain13.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain14.status
until [ -f chain13.status ]; do sleep 20; done
export EXCLUSIVE_OWNER=claude-epic-3450 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3450
{
    git -C tree-c checkout -q -- . && git -C tree-c checkout -q --detach "$(cat base.commit)" && git -C tree-c apply "$PWD/v12.patch" &&
    python3 gate_patch.py tree-c/src/buster/compiler/typed_stream.c && python3 inline_patch.py tree-c/src/buster/compiler/typed_stream.c &&
    (cd tree-c && ~/buster-fast-bench/exclusive.sh timeout -k 5 560 ./build.sh --config Release) &&
    cp tree-c/build/compiler compiler-ghead12i && sha256sum compiler-ghead12i > compiler-ghead12i.sha256 &&
    nm -n tree-c/build/compiler | grep -E " tier0_validate_accepts| tier0_scan_| tier0_preserve_valid| tier0_validate_tables" > compiler-ghead12i.nm && echo ok > mk-ghead12i.status
} > mk-ghead12i.log 2>&1
if [ "$(cat mk-ghead12i.status 2>/dev/null)" = ok ]; then
    ./tgate2.sh t22 15 ghead12 ghead12i
    python3 tgate_table.py t22 ghead12 ghead12i > t22.md; python3 rest_table.py t22 ghead12 ghead12i > t22-rest.md
fi
echo done > chain14.status
