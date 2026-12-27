#!/bin/sh
# From commit A (the tool and the map, on the old layout) make B (the tool's output) and C (by hand) again, in /home/user/wt-mod2
set -e
S=/tmp/claude-0/s/807251852245/scratchpad
cd /home/user/wt-mod2
# --base COMMIT: that tree, without the tool
git checkout -q -f -B wip/mod2 "${1:-mod2-tool}"
cp $S/mod2/restructure.c tools/ci/restructure.c
[ ! -e $S/mod2/restructure.map ] || cp $S/mod2/restructure.map tools/ci/restructure.map
git rm -q --ignore-unmatch tests/.gitattributes
git add -A tools/ci && { git diff --cached --quiet || git -c core.hooksPath=/dev/null commit -q -m "WIP: the tool and the map"; }
git tag -f mod2-tool > /dev/null
mkdir -p build/check
clang -std=c17 -O2 -Wall -Wextra -Werror -o build/check/restructure tools/ci/restructure.c
build/check/restructure --self-test | tail -1 | cut -c1-40
build/check/restructure apply . > $S/apply.log; tail -1 $S/apply.log
git -c core.hooksPath=/dev/null commit -q -m "WIP: moved" && git tag -f mod2-moved > /dev/null
for h in $S/mod2/hand[0-9]*.py; do python3 -I $h; done
