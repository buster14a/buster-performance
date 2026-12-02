#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
base=60c258c9107e5561a6c29a16fca3284773b25acb
merge=124f62c3ef374d3cef7fd64407ee90e225bf3e7c
main=7d7620708c8d1553f5a73e8bb85c86c091609029
mkdir -p raw
git init --quiet sources
git -C sources fetch --no-tags --depth=1 https://github.com/buster14a/buster.git "$base" "$merge" "$main"
export EXCLUSIVE_OWNER=2540-codex-6b106bdb
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2540
export CORES_LINK=$EXCLUSIVE_LINK
for entry in "before:$base" "merged:$merge" "main:$main"; do
    label=${entry%%:*}
    commit=${entry#*:}
    git -C sources worktree add --quiet --detach "$PWD/$label" "$commit"
    export EXCLUSIVE_TITLE="SQLite debug #2540: build $label"
    export CORES_TITLE=$EXCLUSIVE_TITLE
    lock=("$HOME/buster-fast-bench/exclusive.sh")
    allocation=()
    if command -v cores > /dev/null; then
        allocation=(cores --all --)
    fi
    (
        cd "$label"
        "${allocation[@]}" "${lock[@]}" timeout -k 5 420 \
            env BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --target compiler
        sha256sum build/compiler
    ) > "raw/build-$label.log" 2>&1 || { cat "raw/build-$label.log"; exit 1; }
    touch "raw/build-$label.done"
done
