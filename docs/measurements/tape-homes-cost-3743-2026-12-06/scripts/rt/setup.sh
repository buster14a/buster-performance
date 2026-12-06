#!/bin/bash
# setup.sh: W on tmpfs; the inputs compiler-comparison-2026-11-30's harness had (its directory on the host was removed
# on 2026-12-06): Lua 5.4.8, speedtest1.c and the unity file, the Lua scripts, the musl workload and its list, checked
# by hash; the direct path's programs from tape-homes-3820-2026-12-05's working directory (c84011a1's build).
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/bin $W/results
cd $O
printf '%s  %s\n' b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675 inputs/speedtest1.c \
    4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae inputs/lua-5.4.8.tar.gz \
    0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d $SQLITE/sqlite3.c | sha256sum --check
[ -d inputs/lua-5.4.8 ] || tar -xzf inputs/lua-5.4.8.tar.gz -C inputs
printf '#include "sqlite3.c"\n#define randomFunc speedtest1_randomFunc\n#include "speedtest1.c"\n' > inputs/speedtest1-unity.c
(cd $MUSL && ls src/*/*.c src/*/x86_64/*.c) | cmp - lists/musl.units
for s in arithmetic calls closures strings tables; do cmp scripts/lua/$s.lua $HOME/buster-fast-bench/2829-claude/inputs/scripts/$s.lua; done
R=/tmp/3820-claude-g1/homes
for p in lua speedtest1 bench; do cp -n $R/bin/$p-direct $W/bin/; done
cp -n $R/results/quality/check.direct.log $R/results/quality/check.homes6.log $W/results/
sha256sum $W/bin/*-direct > $W/results/direct.sha256
[ -f $W/configs.tsv ] || printf 'direct\tdirect\t-\n' > $W/configs.tsv
echo setup-done
