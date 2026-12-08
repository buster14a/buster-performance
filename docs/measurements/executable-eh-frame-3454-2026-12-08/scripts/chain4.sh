#!/bin/bash
# Builds eh4 (the reader's fourth form: heads by scalar loads, the stop's result in registers) and gates it against eb0.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
rm -f chain4.status
./mke.sh eh4 eb8621e6 eh4.patch > mke-eh4.out 2>&1
if [ "$(cat mke-eh4.status 2>/dev/null)" = ok ]; then ./rune.sh ge4 3 eb0 eh4 > rune-ge4.out 2>&1; fi
echo done > chain4.status
