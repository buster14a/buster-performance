#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-1337 EXCLUSIVE_TITLE="Profile the scalar certificate on frozen SQLite" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1337
lock=$HOME/buster-fast-bench/exclusive.sh
compiler=${1:-../baseline}
tag=${2:-main}
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$corpus/sqlite/sqlite3.c" | sha256sum -c
unset CPATH C_INCLUDE_PATH
export SOURCE_DATE_EPOCH=1792454400
flags=(--predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --no-default-config --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" "$corpus/sqlite/sqlite3.c")
for r in 1 2 3; do
 "$lock" timeout 150 taskset -c 2 "$compiler" benchmark-tier1-code-certificate "${flags[@]}" > "$tag-$r.log"
done
"$lock" timeout 120 taskset -c 2 perf record -e cycles:u -F 999 -o "$tag.perf" -- "$compiler" benchmark-tier1-code-certificate --only decode "${flags[@]}" > "$tag-profile.log"
perf report --stdio -i "$tag.perf" > "$tag-profile.txt"
