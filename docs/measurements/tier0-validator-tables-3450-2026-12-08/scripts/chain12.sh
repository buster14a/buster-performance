#!/bin/bash
# chain12.sh: the base's gate build against a fresh copy of the same file: what a new file's pages alone read.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain12.status
grep -E "FileHugePages|FilePmdMapped|AnonHugePages|MemFree|Cached" /proc/meminfo > chain12.meminfo
cp compiler-gbase9 compiler-gbase9copy
cmp compiler-gbase9 compiler-gbase9copy && echo same >> chain12.meminfo
./tgate.sh t18 5 gbase9 gbase9copy
python3 tgate_table.py t18 gbase9 gbase9copy > t18.md; python3 rest_table.py t18 gbase9 gbase9copy > t18-rest.md
grep -E "FileHugePages|FilePmdMapped|AnonHugePages|MemFree|Cached" /proc/meminfo >> chain12.meminfo
echo done > chain12.status
