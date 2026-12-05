set -euo pipefail
export EXCLUSIVE_OWNER=codex-2038
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2038
export BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0
lock=$HOME/buster-fast-bench/exclusive.sh
git init -q --template= head
git -C head remote add origin https://github.com/buster14a/buster.git
for ref in e4cb8961a46ac274f9b52775393eaaa8fcc2889e 8ec8ec8e2459ad457cabbdf0ee1796cb27d6c340 a847fd0e625358fe201e364f709a91a5545fdc18; do
    timeout 90s git -C head fetch -q --depth=1 origin "$ref"
done
git -C head checkout -q --detach e4cb8961a46ac274f9b52775393eaaa8fcc2889e
git -C head worktree add -q --detach ../base 8ec8ec8e2459ad457cabbdf0ee1796cb27d6c340
export PATH="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH"
test "$(clang -dumpversion)" = 23.1.4
for side in head base; do
    EXCLUSIVE_TITLE="Compiler portfolio $side Release build" timeout -k 15s 780s "$lock" \
        timeout --kill-after=15s 540s bash -c 'cd "$1"; ./build.sh --config Release --jobs 8' bash "$side"
    printf 'Built %s\n' "$side"
done
date -u +%FT%TZ > setup.complete
