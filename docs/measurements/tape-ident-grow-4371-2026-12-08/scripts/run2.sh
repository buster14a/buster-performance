#!/bin/bash
D=~/buster-fast-bench/4371-claude
export EXCLUSIVE_OWNER=claude-4371 EXCLUSIVE_TITLE="#4371 identifier table growth: 9700X before/after/fix" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4371
cd $D
[ -d fix ] || git clone -q after fix
cd fix && git checkout -q -f 6cecb35aa999c27913b237b6699b0623d9ebe43d && git fetch -q https://github.com/buster14a/buster claude/ident-grow-branchless-4371 && git -c user.name=bench -c user.email=bench@localhost cherry-pick 544bfe684c72ce2217af015e4b30fd9b3c88a5e6 > /dev/null && git log --oneline -2 || exit 1
~/buster-fast-bench/exclusive.sh timeout -k 10 1800 ./build.sh --config Release > $D/build-fix.log 2>&1 || { echo build-failed; exit 1; }
cp build/compiler $D/compiler-fix
cd $D && mkdir -p run1 && mv -f results.tsv objects.log system.log busy.log perf-*.txt run1/ 2>/dev/null
export COMPILERS="before after fix"
sed -i 's/for c in before after; do/for c in before after fix; do/' measure.sh
sed -i '/^python3 - <<.PY./,/^PY$/d' measure.sh
./measure.sh
