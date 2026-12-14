#!/bin/bash
# #1432: c077 exactly as 9700x.yml runs it (BUSTER_HOST_ARCH=znver5, BUSTER_DEBUG_INFO=0, Release; measure-compile --runs
# 3 on CPU 2 against tools/ci/compile-instructions.txt), at main's commit SHA. Build and step each hold the lock alone.
set -u
sha=$1
D=~/buster-fast-bench/1432-claude-bisect
mkdir -p "$D" && cd "$D"
[ -d c077-src ] || git clone -q --shared src c077-src
cd c077-src
git fetch -q https://github.com/buster14a/buster main || exit 1
git checkout -q --detach "$sha" || exit 1
echo "head $(git rev-parse HEAD)"
export EXCLUSIVE_OWNER=claude-1432 EXCLUSIVE_TITLE="1432: c077's count at main, as 9700x.yml builds it" \
    EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1432
BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > "$D/c077-build-$sha.log" 2>&1
status=$?
echo "BUILD exit $status: $(tail -1 "$D/c077-build-$sha.log")"
[ $status -eq 0 ] || exit 1
sha256sum build/compiler
cat > "$D/c077-step.sh" <<'EOF'
sqlite="${BUSTER_MEASUREMENT_CORPUS:-/var/lib/buster-9700x/corpora/preprocessor-391e729af658}/sqlite"
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check
echo "nmi_watchdog=$(cat /proc/sys/kernel/nmi_watchdog) $(date -u +%FT%TZ)"
taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline tools/ci/compile-instructions.txt -- \
  -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c"
EOF
for round in 1 2
do
    ~/buster-fast-bench/exclusive.sh bash "$D/c077-step.sh" > "$D/c077-$sha-$round.log" 2>&1
    echo "C077 round $round exit $?: $(grep -h '^instructions:' "$D/c077-$sha-$round.log" | head -1)"
done
echo "C077 DONE"
