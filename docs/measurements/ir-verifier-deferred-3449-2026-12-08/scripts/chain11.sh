#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
rm -f chain11.status
./mk.sh commit commit.patch
sha256sum compiler-final compiler-commit compiler-tfinal compiler-tcommit > commit-identical.txt
echo done > chain11.status
