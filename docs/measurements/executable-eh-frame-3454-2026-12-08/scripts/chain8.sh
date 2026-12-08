#!/bin/bash
# After chain7: the cancelled store-to-load forwards, by IBS, in two rows of eh5 and of eb0.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
rm -f chain8.status
until [ -e chain7.status ]; do sleep 20; done
./pk.sh eh5 5 2 6000
./pk.sh eb0 5 2 6000
./pk.sh eh5 0 1 6000
echo done > chain8.status
