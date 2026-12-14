#!/bin/bash
# #4246's G2: the plain -c of the frozen sqlite3.c, user instructions, base and head Release builds, under the lock.
set -u
D=~/buster-fast-bench/4246-claude; cd $D
export EXCLUSIVE_OWNER=claude-4246 EXCLUSIVE_TITLE="tape parity: __float128 (#4246)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4246
L=~/buster-fast-bench/exclusive.sh
for t in head:391b2b3e0886081d8ce0b6ec1a21923ec72e7460 f128:84d5d6d513dc7140e55186cfda3da04e70a96c12; do
  n=${t%%:*}; c=${t#*:}
  if [ ! -d $n ]; then git clone -q https://github.com/buster14a/buster $n; fi
  (cd $n && git fetch -q origin main claude/tape-int128-4246 claude/tape-float128-4246; git checkout -q "$c" || exit 1; git log -1 --format='%H %s' > ../$n.commit)
  (cd $n && $L ./build.sh --config Release) > $n.build.log 2>&1 || { echo "$n build failed"; exit 1; }
done
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
for round in 3 4; do for n in base head f128; do
  $L bash -c "cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5; cd $n && taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline tools/ci/compile-instructions.txt -- ${options[*]} -o /tmp/4246-claude.o; cat /proc/loadavg" > $n.measure$round.log 2>&1
  echo "== $n round $round"; grep -i 'instruction' $n.measure$round.log | head -5
done; done
echo done
