#!/bin/bash
cd ~/buster-fast-bench/3453-claude-epic || exit 1
rm -f eh/chain1.status
./eh/mke.sh eb0 eb8621e6007f74b33963585bd5dd4d010f0982d9 eb0.patch
./eh/mke.sh eh1 eb8621e6007f74b33963585bd5dd4d010f0982d9 eh1.patch
if [ "$(cat eh/mke-eb0.status)" = ok ] && [ "$(cat eh/mke-eh1.status)" = ok ]; then ./eh/rune.sh ge1 3 eb0 eh1; fi
echo done > eh/chain1.status
