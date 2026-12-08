#!/bin/bash
# Builds eh2 (the reader's second form) and gates it against eb0.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
rm -f chain2.status
./mke.sh eh2 eb8621e6 eh2.patch > mke-eh2.out 2>&1
if [ "$(cat mke-eh2.status 2>/dev/null)" = ok ]; then ./rune.sh ge2 3 eb0 eh2 > rune-ge2.out 2>&1; fi
echo done > chain2.status
