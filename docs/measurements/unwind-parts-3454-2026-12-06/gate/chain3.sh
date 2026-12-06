#!/bin/bash
# chain3.sh: the backend chain with CFI and -c -g of sqlite3.c, main against head2.
cd ~/buster-fast-bench/3454-unwind-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE=unwind-writer EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
rm -f chain3.status
$HOME/buster-fast-bench/exclusive.sh ./compile.sh c2 5 main head2
echo done > chain3.status
