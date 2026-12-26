#!/usr/bin/env bash
# Run in a new scratch directory with the two code trees as arguments.
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd)
base=$(realpath "$1")
head=$(realpath "$2")
mapfile -d '' -t flags < <(cd "$base" && BUSTER_HOST_ARCH=v3 ./build.sh print-host-flags)
test "${#flags[@]}" -ge 2
opts=(-std=c17 -O3 -fsanitize=undefined -fno-sanitize-recover=all -Wall -Wextra -Werror)
bash "$src/extract.sh" "$head/src/buster/compiler/c_wavefront_lower.c" "$base/src/buster/compiler/c_wavefront_lex.c" "$src/oracle.c" > verify.c
for cc in clang gcc; do
    "$cc" -march=native "${opts[@]}" verify.c -o "verify-$cc"
    ./"verify-$cc"
done
v3() {
    clang "${flags[@]}" "${opts[@]}" -I"$base/src" -include buster/compiler/host_isa.h "$1.c" -o "$1-v3"
    ./"$1-v3"
}
v3 verify
bash "$src/lazy.sh" "$base" "$head"
v3 lazy
