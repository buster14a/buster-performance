#!/bin/bash
# Sets up ~/buster-fast-bench/3449-claude-epic: a clone at main, two build trees (plain and with the timing patch).
set -uo pipefail
D=~/buster-fast-bench/3449-claude-epic
mkdir -p "$D" && cd "$D"
rm -f setup.status
{
    if [ ! -d base ]; then git clone -q https://github.com/buster14a/buster base || exit 1; fi
    git -C base fetch -q origin main && git -C base checkout -q --detach "$1" || exit 1
    git -C base rev-parse HEAD > base.commit
    for kind in p t; do
        if [ ! -d tree-$kind ]; then git clone -q --shared base tree-$kind || exit 1; fi
    done
    if [ ! -d lua-5.4.8 ]; then cp -r ~/buster-fast-bench/3449-claude-fable/lua-5.4.8 lua-5.4.8 || exit 1; fi
} > setup.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > setup.status || echo "failure $status" > setup.status
