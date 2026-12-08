#!/bin/bash
# Builds eh3 (the reader's third form) and gates it against eb0.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
rm -f chain3.status
./mke.sh eh3 eb8621e6 eh3.patch > mke-eh3.out 2>&1
if [ "$(cat mke-eh3.status 2>/dev/null)" = ok ]; then ./rune.sh ge3 3 eb0 eh3 > rune-ge3.out 2>&1; fi
echo done > chain3.status
