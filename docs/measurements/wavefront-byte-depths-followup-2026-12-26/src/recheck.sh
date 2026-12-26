#!/usr/bin/env bash
# Run in the retained directory of the optimized values fixture suite.
# Check the two executable results even if an old runner compared two timeouts.
set -euo pipefail
dst=$(realpath "$1")
mkdir -p "$dst"
for arm in clang opt; do
    file=atomic_rmw.$arm
    sha256sum "$file"
    time timeout 30 "./$file" > "$dst/$arm.out"
    test -s "$dst/$arm.out"
    grep -qx 'threaded 1' "$dst/$arm.out"
    echo "$arm exited 0"
    cat "$dst/$arm.out"
done
cmp "$dst"/{clang,opt}.out
n=0
for path in *.clang.out;do
    base=${path%.clang.out}
    if [[ "$base" != atomic_rmw ]];then
        test -s "$path"
        test -s "$base.opt.out"
        cmp "$path" "$base.opt.out"
        n=$((n+1))
    fi
done
test "$n" = 212
echo "$n other pairs have nonempty, equal output"
